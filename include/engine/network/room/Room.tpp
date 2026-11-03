/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Room template implementation (included by Room.hpp)
*/

#pragma once

#include <exception>
#include <iostream>
#include "engine/network/room/Room.hpp"

namespace engine::net {

template <typename Game>
Room<Game>::Room(uint8_t roomId, NetworkServer &network)
    : id(roomId), game(queue, network)
{
    // started last: the game has to exist before its thread
    thread = std::thread([this]() {
        try {
            game.run();
        } catch (const std::exception &e) {
            std::cerr << "Room " << static_cast<int>(id) << " crashed: " << e.what() << "\n";
        }
    });
}

template <typename Game>
Room<Game>::~Room()
{
    game.stop();
    if (thread.joinable())
        thread.join();
}

}
