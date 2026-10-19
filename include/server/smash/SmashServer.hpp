/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** SmashServer
*/

#ifndef SMASHSERVER_HPP_
#define SMASHSERVER_HPP_

#include <atomic>
#include <chrono>
#include <cstdint>
#include <optional>
#include <unordered_map>
#include "protocol/Protocol.hpp"
#include "server/NetworkServer.hpp"
#include "server/PacketsQueue.hpp"
#include "server/smash/Player.hpp"

// Game thread: reads the packets received by NetworkServer, runs at a fixed tick rate
// and sends a snapshot to every player after each tick.
class SmashServer {
    public:
        static constexpr uint8_t MAX_PLAYERS = 4;
        static constexpr std::chrono::seconds TIMEOUT{3}; // no packet for that long: the client crashed

        SmashServer(PacketsQueue<smashPacket::Packet> &packetsQueue, NetworkServer &network);

        void run();
        void stop();

    private:
        PacketsQueue<smashPacket::Packet> &_packetsQueue;
        NetworkServer &_network;
        std::unordered_map<int, Player> _players; // key: clientId given by NetworkServer
        smashPacket::MatchPhase _phase = smashPacket::MatchPhase::WAITING;
        std::atomic<bool> _running{true}; // true from the start: a stop() before run() is not lost
    
    protected:
        // Received packets
        void handlePackets();
        void handlePacket(smashPacket::Packet &packet);
        void onConnect(int clientId);

        // Sent packets
        void send(int clientId, smashPacket::OpCode opcode);
        void send(int clientId, smashPacket::OpCode opcode, uint8_t data);
        void sendToAll(smashPacket::Packet packet);
        void sendSnapshot();

        // Players
        std::optional<uint8_t> findFreeSlot() const;
        void removePlayer(int clientId, const char *reason);
        void checkTimeouts();

};

#endif /* !SMASHSERVER_HPP_ */
