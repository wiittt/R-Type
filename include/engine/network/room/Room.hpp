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
// Game needs: Game(PacketsQueue<Packet> &roomQueue, NetworkServer &network), run(), stop()
template <typename Game>
struct Room {
    Room(uint8_t id, NetworkServer &network);
    ~Room(); // stops the game and waits for its thread

    uint8_t id;
    PacketsQueue<Packet> queue; // in: packets of its players
    Game game;
    std::thread thread;
};

}

#include "engine/network/room/Room.tpp"

#endif /* !ENGINE_ROOM_HPP_ */
