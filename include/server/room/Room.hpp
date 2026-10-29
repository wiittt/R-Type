/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Room
*/

#ifndef ROOM_HPP_
#define ROOM_HPP_

#include <cstdint>
#include <thread>
#include "engine/network/NetworkServer.hpp"
#include "engine/network/Packet.hpp"
#include "engine/network/PacketsQueue.hpp"
#include "server/smash/SmashServer.hpp"

// One game instance, with its own thread
struct Room {
    Room(uint8_t id, engine::net::NetworkServer &network);
    ~Room(); // stops the game and waits for its thread

    uint8_t id;
    engine::net::PacketsQueue<engine::net::Packet> queue; // in: packets of its players
    SmashServer server;
    std::thread thread;
};

#endif /* !ROOM_HPP_ */
