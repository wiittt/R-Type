/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** RoomManager
*/

#ifndef ROOMMANAGER_HPP_
#define ROOMMANAGER_HPP_

#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>
#include "protocol/Protocol.hpp"
#include "server/NetworkServer.hpp"
#include "server/PacketsQueue.hpp"
#include "server/room/Room.hpp"

// Receives every packet: answers the lobby opcodes itself and gives the others to the room of the client.
// It owns the clients: only it calls NetworkServer::removeClient.
class RoomManager {
    public:
        static constexpr uint8_t MAX_ROOMS = 8; // one thread each
        // Above SmashServer::TIMEOUT so the room notices first, under NetworkServer::CLIENT_IDLE_TIMEOUT
        static constexpr std::chrono::seconds TIMEOUT{5};

        RoomManager(PacketsQueue<smashPacket::Packet> &packetsQueue, NetworkServer &network);

        void run();
        void stop();

    private:
        struct Client {
            int room = -1; // -1: in the lobby
            std::chrono::steady_clock::time_point lastSeen = std::chrono::steady_clock::now();
        };

        // Received packets (RoomPackets.cpp)
        void handlePackets();
        void handlePacket(smashPacket::Packet &packet);

        // Sent packets (RoomPackets.cpp)
        void send(int clientId, smashPacket::OpCode opcode);
        void sendRoomList(int clientId);
        static void sendToRoom(Room &room, int clientId, smashPacket::OpCode opcode);

        // Clients in the lobby and in the rooms (HandleClients.cpp)
        void createRoom(int clientId);
        void joinRoom(int clientId, uint8_t roomId);
        void leaveRoom(int clientId);
        void disconnect(int clientId);
        void checkTimeouts();

        // Rooms (RoomManager.cpp)
        void removeEmptyRooms();
        Room *findRoom(int roomId);
        int findFreeRoomId() const; // -1: MAX_ROOMS reached
        uint8_t countPlayers(uint8_t roomId) const;

        PacketsQueue<smashPacket::Packet> &_packetsQueue;
        NetworkServer &_network;
        std::vector<std::unique_ptr<Room>> _rooms;
        std::unordered_map<int, Client> _clients; // key: clientId given by NetworkServer
        std::atomic<bool> _running{true};
};

#endif /* !ROOMMANAGER_HPP_ */
