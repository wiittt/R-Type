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
        handleRoomMessages();
        checkTimeouts();
        removeEmptyRooms();
        _network.sendPendingPackets();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    _rooms.clear();
}

template <typename Rules>
void RoomManager<Rules>::stop()
{
    _running = false;
}

// Rooms

// A room can refuse a client the manager let in (for Smash: its match started meanwhile).
// It says so with a Rules::ROOM_LEAVE in its out-queue, and the client goes back to the lobby.
template <typename Rules>
void RoomManager<Rules>::handleRoomMessages()
{
    for (const auto &room : _rooms) {
        for (Packet &message : room->queue.popAllOutQueue()) {
            if (message.getData().empty() || message.decodeData<uint8_t>() != Rules::ROOM_LEAVE)
                continue;
            auto client = _clients.find(message.getClientId());

            // only if it is still in this room: it may have joined another one since
            if (client != _clients.end() && client->second.room == room->id)
                leaveRoom(client->first);
        }
    }
}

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
