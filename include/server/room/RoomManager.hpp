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
#include <cstddef>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>
#include "engine/network/NetworkServer.hpp"
#include "protocol/Protocol.hpp"
#include "server/room/Room.hpp"

// Receives every packet: answers the lobby opcodes itself and gives the others to the room of the client.
// It owns the clients: only it calls NetworkServer::removeClient.
class RoomManager {
    public:
        static constexpr uint8_t MAX_ROOMS = 8; // one thread each
        // Above SmashServer::TIMEOUT so the room notices first, under NETWORK_IDLE_TIMEOUT
        static constexpr std::chrono::seconds TIMEOUT{5};

        // Given to the engine's NetworkServer: addresses it keeps, lobby included
        static constexpr std::size_t MAX_CLIENTS = MAX_ROOMS * SmashServer::MAX_PLAYERS;
        // Given to the engine's NetworkServer: when its table is full, it forgets an address silent for that long.
        // Must stay longer than TIMEOUT, or a client could be forgotten while the manager still uses it.
        static constexpr std::chrono::seconds NETWORK_IDLE_TIMEOUT{10};

        explicit RoomManager(engine::net::NetworkServer &network);

        void run();
        void stop();

    private:
        struct Client {
            int room = -1; // -1: in the lobby
            std::chrono::steady_clock::time_point lastSeen = std::chrono::steady_clock::now();
        };

        // Received packets (RoomPackets.cpp)
        void handlePackets();
        void handlePacket(engine::net::Packet &packet);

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

        engine::net::NetworkServer &_network; // every packet comes in and goes out through it
        std::vector<std::unique_ptr<Room>> _rooms;
        std::unordered_map<int, Client> _clients; // key: clientId given by NetworkServer
        std::atomic<bool> _running{true};
};

#endif /* !ROOMMANAGER_HPP_ */
