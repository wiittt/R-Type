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
#include "protocol/Packet.hpp"
#include "server/NetworkServer.hpp"
#include "server/PacketsQueue.hpp"
#include "server/smash/SmashServer.hpp"

// One game instance, with its own thread
struct Room {
    Room(uint8_t id, PacketsQueue<smashPacket::Packet> &networkQueue, NetworkServer &network);
    ~Room(); // stops the game and waits for its thread

    uint8_t id;
    PacketsQueue<smashPacket::Packet> queue; // in: packets of its players
    SmashServer server;
    std::thread thread;
};

#endif /* !ROOM_HPP_ */
