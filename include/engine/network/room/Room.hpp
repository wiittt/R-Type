/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Room
*/

#ifndef ENGINE_ROOM_HPP_
#define ENGINE_ROOM_HPP_

#include <cstdint>
#include <thread>
#include "engine/network/NetworkServer.hpp"
#include "engine/network/Packet.hpp"
#include "engine/network/PacketsQueue.hpp"

namespace engine::net {

// One game instance, with its own thread.
// Game needs Game(PacketsQueue<Packet> &roomQueue, NetworkServer &network), run(), stop()
// The game reads its packets from the in-queue. When it refuses a client by itself, it pushes
// a Rules::ROOM_LEAVE for that client to the out-queue, so the RoomManager puts it back in the lobby.
template <typename Game>
struct Room {
    Room(uint8_t id, NetworkServer &network);
    ~Room();

    uint8_t id;
    PacketsQueue<Packet> queue; // in: manager -> game, out: game -> manager
    Game game;
    std::thread thread;
};

}

#include "engine/network/room/Room.tpp"

#endif /* !ENGINE_ROOM_HPP_ */
