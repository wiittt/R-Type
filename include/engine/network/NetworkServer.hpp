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
#include <deque>
#include <map>
#include <thread>
#include <unordered_map>
#include <vector>
#include "engine/network/Packet.hpp"
#include "engine/network/PacketsQueue.hpp"

namespace engine::net {

// Compteurs simples pour le profiling / Lagometer
struct NetworkStats {
    uint64_t packetsIn = 0;
    uint64_t packetsOut = 0;
    uint64_t bytesIn = 0;
    uint64_t bytesOut = 0;
    uint64_t packetsDropped = 0;
};

// Serveur UDP : le jeu ne touche jamais un socket, il lit et envoie seulement des Packets.
// Un Packet reçu porte le clientId de l'expéditeur, un Packet envoyé celui du destinataire.
class NetworkServer {
    public:
        // maxClients : nombre d'adresses distinctes retenues (protection mémoire / flood)
        // idleTimeout : table pleine, une adresse muette depuis ce délai est oubliée pour faire de la place.
        // Doit rester supérieur au timeout du jeu pour ne jamais oublier un joueur.
        // Toujours pleine : le client non épinglé muet depuis le plus longtemps est oublié (voir setPinned).
        NetworkServer(uint16_t port, std::size_t maxClients, std::chrono::seconds idleTimeout);
        ~NetworkServer();

        NetworkServer(const NetworkServer &) = delete;
        NetworkServer &operator=(const NetworkServer &) = delete;

        void start();
        void stop();

        // À appeler depuis le thread de jeu : tous les paquets reçus depuis le dernier appel
        std::deque<Packet> receiveAll();

        // À appeler depuis le thread de jeu : met le paquet en attente pour packet.getClientId()
        // Il part au prochain sendPendingPackets()
        void send(const Packet &packet);

        // À appeler depuis le thread de jeu : envoie tous les paquets en attente
        void sendPendingPackets();

        // À appeler depuis le thread de jeu quand un client se déconnecte / timeout
        // Libère son clientId.
        void removeClient(int clientId);

        // À appeler depuis le thread de jeu : un client épinglé (un joueur dans une partie) n'est jamais
        // oublié pour faire de la place. Les autres (lobby, adresse inconnue) peuvent l'être quand la
        // table est pleine : des datagrammes envoyés depuis plein d'adresses ne bloquent plus le serveur.
        void setPinned(int clientId, bool pinned);

        // Stats
        NetworkStats getStats() const;

    private:
        void startReceive();
        void handleReceive(const asio::error_code &ec, std::size_t bytesRecvd);
        void runNetworkThread();
        int getOrCreateClientId(const asio::ip::udp::endpoint &endpoint);
        void forgetIdleClients(std::chrono::steady_clock::time_point now);
        void forgetOldestUnpinnedClient();

        asio::io_context _ioContext;
        asio::ip::udp::socket _socket;
        asio::ip::udp::endpoint _remoteEndpoint;

        // +1 octet pour détecter les datagrammes trop gros
        std::array<uint8_t, MAX_PACKET_SIZE + 1> _recvBuffer;

        // Table endpoint <-> clientId. Accédée UNIQUEMENT par le thread réseau
        struct ClientEntry {
            int id;
            std::chrono::steady_clock::time_point lastSeen; // dernier datagramme reçu
            uint16_t nextSequence = 0; // numéro du prochain datagramme envoyé à ce client
            bool pinned = false; // jamais oublié pour faire de la place (voir setPinned)
        };
        std::map<asio::ip::udp::endpoint, ClientEntry> _endpointToId;
        std::unordered_map<int, asio::ip::udp::endpoint> _idToEndpoint;
        int _nextClientId = 0;
        std::size_t _maxClients;
        std::chrono::seconds _idleTimeout;

        // In-queue : thread réseau -> thread de jeu. Out-queue : thread de jeu -> thread réseau
        PacketsQueue<Packet> _packetsQueue;
        std::thread _networkThread;
        std::atomic<bool> _running{false};

        std::atomic<uint64_t> _packetsIn{0};
        std::atomic<uint64_t> _packetsOut{0};
        std::atomic<uint64_t> _bytesIn{0};
        std::atomic<uint64_t> _bytesOut{0};
        std::atomic<uint64_t> _packetsDropped{0};
};

}

#endif /* !NETWORKSERVER_HPP_ */
