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
#include <cstdint>
#include <map>
#include <thread>
#include <unordered_map>
#include <vector>
#include "Packet.hpp"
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
        
        NetworkServer(uint16_t port, PacketsQueue<smashPacket::Packet> &packetsQueue);
        ~NetworkServer();

        NetworkServer(const NetworkServer &) = delete;
        NetworkServer &operator=(const NetworkServer &) = delete;

        void start();
        void stop();

        // Stats
        NetworkStats getStats() const;

    private:
        void runNetworkThread();

        asio::io_context _ioContext;
        asio::ip::udp::socket _socket;
        asio::ip::udp::endpoint _remoteEndpoint;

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