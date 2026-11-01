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

// Receives every packet: answers the lobby opcodes itself and gives the others to the room of the client.
// It owns the clients: only it calls NetworkServer::removeClient.
//
// The engine knows nothing about the game: everything it needs comes from Rules.
//   using Game                  run in each room, see Room.hpp
//   using RoomInfo              one entry of the room list
//   MAX_ROOMS, MAX_PLAYERS      limits (MAX_PLAYERS per room)
//   TIMEOUT                     a silent client is forgotten after it
//   NETWORK_IDLE_TIMEOUT        to give to NetworkServer, longer than TIMEOUT
//   Lobby opcodes (uint8_t)     CONNECT, LIST_ROOMS, ROOM_LIST, CREATE_ROOM, JOIN_ROOM (+ roomId u8),
//                               LEAVE_ROOM, DISCONNECT, REJECT
//   Room opcodes (uint8_t)      ROOM_JOIN, ROOM_LEAVE: given to a room when a client joins or leaves it
//   bool joinable(const Game &)                       can a new player join now
//   RoomInfo roomInfo(id, players, const Game &)      entry of the room list
//   void writeRoomList(Packet &, const std::vector<RoomInfo> &)
template <typename Rules>
class RoomManager {
    public:
        using Game = typename Rules::Game;

        // Given to NetworkServer: addresses it keeps, lobby included
        static constexpr std::size_t MAX_CLIENTS = Rules::MAX_ROOMS * Rules::MAX_PLAYERS;
        static_assert(Rules::TIMEOUT < Rules::NETWORK_IDLE_TIMEOUT,
            "NetworkServer must never forget a client the RoomManager still uses");

        explicit RoomManager(NetworkServer &network);

        void run();
        void stop();

    private:
        struct Client {
            int room = -1; // -1: in the lobby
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
        void removeEmptyRooms();
        Room<Game> *findRoom(int roomId);
        int findFreeRoomId() const; // -1: MAX_ROOMS reached
        uint8_t countPlayers(uint8_t roomId) const;

        NetworkServer &_network; // every packet comes in and goes out through it
        std::vector<std::unique_ptr<Room<Game>>> _rooms;
        std::unordered_map<int, Client> _clients; // key: clientId given by NetworkServer
        std::atomic<bool> _running{true};
};

}

#include "engine/network/room/RoomManager.tpp"
#include "engine/network/room/RoomPackets.tpp"
#include "engine/network/room/HandleClients.tpp"

#endif /* !ENGINE_ROOMMANAGER_HPP_ */
