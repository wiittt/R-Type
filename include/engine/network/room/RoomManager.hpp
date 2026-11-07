/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** RoomManager
*/

#ifndef ENGINE_ROOMMANAGER_HPP_
#define ENGINE_ROOMMANAGER_HPP_

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>
#include "engine/network/NetworkServer.hpp"
#include "engine/network/Packet.hpp"
#include "engine/network/room/Room.hpp"

namespace engine::net {

template <typename Rules>
class RoomManager {
    public:
        using Game = typename Rules::Game;

        static constexpr std::size_t MAX_CLIENTS = Rules::MAX_ROOMS * Rules::MAX_PLAYERS;
        static_assert(Rules::TIMEOUT < Rules::NETWORK_IDLE_TIMEOUT,
            "NetworkServer must never forget a client the RoomManager still uses");

        RoomManager(NetworkServer &network);

        void run();
        void stop();

    private:
        struct Client {
            int room = -1; // -1 in the lobby
            std::chrono::steady_clock::time_point lastSeen = std::chrono::steady_clock::now();
        };

        // Received packets (RoomPackets.tpp)
        void handlePackets();
        void handlePacket(Packet &packet);

        // Sent packets (RoomPackets.tpp)
        void send(int clientId, uint8_t opcode);
        void sendRoomList(int clientId);
        static void sendToRoom(Room<Game> &room, int clientId, uint8_t opcode);

        // Clients in the lobby and in the rooms (HandleClients.tpp)
        void createRoom(int clientId);
        void joinRoom(int clientId, uint8_t roomId);
        void leaveRoom(int clientId);
        void disconnect(int clientId);
        void checkTimeouts();

        // Rooms (RoomManager.tpp)
        void handleRoomMessages();
        void removeEmptyRooms();
        Room<Game> *findRoom(int roomId);
        int findFreeRoomId() const; // -1 if MAX_ROOMS reached
        uint8_t countPlayers(uint8_t roomId) const;

        NetworkServer &_network; // every packet comes in and goes out through it
        std::vector<std::unique_ptr<Room<Game>>> _rooms;
        std::unordered_map<int, Client> _clients; // key is clientId given by NetworkServer
        std::atomic<bool> _running{true};
};

}

#include "engine/network/room/RoomManager.tpp"
#include "engine/network/room/RoomPackets.tpp"
#include "engine/network/room/HandleClients.tpp"

#endif /* !ENGINE_ROOMMANAGER_HPP_ */
