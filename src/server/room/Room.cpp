/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Room
*/

#include "server/room/Room.hpp"
#include <exception>
#include <iostream>

Room::Room(uint8_t roomId, PacketsQueue<smashPacket::Packet> &networkQueue, NetworkServer &network)
    : id(roomId), server(queue, networkQueue, network)
{
    thread = std::thread([this]() {
        try {
            server.run();
        } catch (const std::exception &e) {
            std::cerr << "Room " << static_cast<int>(id) << " crashed: " << e.what() << "\n";
        }
    });
}

Room::~Room()
{
    server.stop();
    if (thread.joinable())
        thread.join();
}
