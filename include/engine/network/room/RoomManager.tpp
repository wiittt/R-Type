/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** RoomManager template implementation (included by RoomManager.hpp)
*/

#pragma once

#include <iostream>
#include <thread>
#include "engine/network/room/RoomManager.hpp"

namespace engine::net {

template <typename Rules>
RoomManager<Rules>::RoomManager(NetworkServer &network)
    : _network(network)
{
}

// Manager loop

template <typename Rules>
void RoomManager<Rules>::run()
{
    while (_running) {
        handlePackets();
        checkTimeouts();
        removeEmptyRooms();
        _network.sendPendingPackets();
        // short sleep: a packet waits at most 1 ms before reaching its room
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    _rooms.clear(); // stops every room
}

template <typename Rules>
void RoomManager<Rules>::stop()
{
    _running = false;
}

// Rooms

template <typename Rules>
void RoomManager<Rules>::removeEmptyRooms()
{
    for (auto it = _rooms.begin(); it != _rooms.end();) {
        if (countPlayers((*it)->id) == 0) {
            std::cout << "Room " << static_cast<int>((*it)->id) << " closed\n";
            it = _rooms.erase(it);
        } else
            ++it;
    }
}

template <typename Rules>
Room<typename Rules::Game> *RoomManager<Rules>::findRoom(int roomId)
{
    for (const auto &room : _rooms) {
        if (room->id == roomId)
            return room.get();
    }
    return nullptr;
}

// The smallest id no room uses or -1 if MAX_ROOMS is reached
template <typename Rules>
int RoomManager<Rules>::findFreeRoomId() const
{
    for (int roomId = 0; roomId < static_cast<int>(Rules::MAX_ROOMS); ++roomId) {
        bool used = false;

        for (const auto &room : _rooms) {
            if (room->id == roomId) {
                used = true;
            }
        }
        if (!used) {
            return roomId;
        }
    }
    return -1;
}

template <typename Rules>
uint8_t RoomManager<Rules>::countPlayers(uint8_t roomId) const
{
    uint8_t count = 0;

    for (const auto &entry : _clients) {
        if (entry.second.room == roomId)
            ++count;
    }
    return count;
}

}
