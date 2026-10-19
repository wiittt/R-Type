/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** NetworkServer
*/

#ifndef NETWORKSERVER_HPP_
#define NETWORKSERVER_HPP_

#include <asio.hpp>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <map>
#include <thread>
#include <unordered_map>
#include <vector>
#include "protocol/Packet.hpp"
#include "PacketsQueue.hpp"

// Compteurs simples pour le profiling / Lagometer
struct NetworkStats {
    uint64_t packetsIn = 0;
    uint64_t packetsOut = 0;
    uint64_t bytesIn = 0;
    uint64_t bytesOut = 0;
    uint64_t packetsDropped = 0;
};

class NetworkServer {
    public:
        // Sous le MTU pour éviter la fragmentation IP
        static constexpr std::size_t MAX_PACKET_SIZE = 1400;
        static constexpr std::size_t MIN_PACKET_SIZE = 1;

        // Limite le nombre d'endpoints distincts retenus (protection mémoire / flood)
        static constexpr std::size_t MAX_CLIENTS = 64;

        // Table pleine : une adresse muette depuis ce délai est oubliée pour faire de la place.
        // Doit rester supérieur au timeout du jeu (SmashServer::TIMEOUT) pour ne jamais oublier un joueur.
        static constexpr std::chrono::seconds CLIENT_IDLE_TIMEOUT{10};

        NetworkServer(uint16_t port, PacketsQueue<smashPacket::Packet> &packetsQueue);
        ~NetworkServer();

        NetworkServer(const NetworkServer &) = delete;
        NetworkServer &operator=(const NetworkServer &) = delete;

        void start();
        void stop();

        // À appeler depuis le thread de jeu : récupère la out-queue et envoie
        void sendPendingPackets();

        // À appeler depuis le thread de jeu quand un client se déconnecte / timeout
        // Libère son clientId.
        void removeClient(int clientId);

        // Stats
        NetworkStats getStats() const;

    private:
        void startReceive();
        void handleReceive(const asio::error_code &ec, std::size_t bytesRecvd);
        void runNetworkThread();
        int getOrCreateClientId(const asio::ip::udp::endpoint &endpoint);
        void forgetIdleClients(std::chrono::steady_clock::time_point now);

        asio::io_context _ioContext;
        asio::ip::udp::socket _socket;
        asio::ip::udp::endpoint _remoteEndpoint;

        // +1 octet pour détecter les datagrammes trop gros
        std::array<uint8_t, MAX_PACKET_SIZE + 1> _recvBuffer;

        // Table endpoint <-> clientId. Accédée UNIQUEMENT par le thread réseau
        struct ClientEntry {
            int id;
            std::chrono::steady_clock::time_point lastSeen; // dernier datagramme reçu
        };
        std::map<asio::ip::udp::endpoint, ClientEntry> _endpointToId;
        std::unordered_map<int, asio::ip::udp::endpoint> _idToEndpoint;
        int _nextClientId = 0;

        // Packet.hpp
        PacketsQueue<smashPacket::Packet> &_packetsQueue;
        std::thread _networkThread;
        std::atomic<bool> _running{false};

        std::atomic<uint64_t> _packetsIn{0};
        std::atomic<uint64_t> _packetsOut{0};
        std::atomic<uint64_t> _bytesIn{0};
        std::atomic<uint64_t> _bytesOut{0};
        std::atomic<uint64_t> _packetsDropped{0};
};

#endif /* !NETWORKSERVER_HPP_ */