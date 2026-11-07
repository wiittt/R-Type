/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** RoomManager clients in the lobby and in the rooms (included by RoomManager.hpp)
*/

#pragma once

#include <iostream>
#include <memory>
#include <vector>
#include "engine/network/room/RoomManager.hpp"

namespace engine::net {

template <typename Rules>
void RoomManager<Rules>::createRoom(int clientId)
{
    // already in a room the client did not get the answer and asks again
    if (_clients[clientId].room != -1) {
        joinRoom(clientId, static_cast<uint8_t>(_clients[clientId].room));
        return;
    }
    int roomId = findFreeRoomId();

    if (roomId == -1) {
        send(clientId, Rules::REJECT);
        return;
    }
    _rooms.push_back(std::make_unique<Room<Game>>(static_cast<uint8_t>(roomId), _network));
    std::cout << "Room " << roomId << " created\n";
    joinRoom(clientId, static_cast<uint8_t>(roomId));
}

// The room itself answers the client accepted or rejected
template <typename Rules>
void RoomManager<Rules>::joinRoom(int clientId, uint8_t roomId)
{
    Client &client = _clients[clientId];
    Room<Game> *room = findRoom(roomId);

    if (room == nullptr) {
        send(clientId, Rules::REJECT);
        return;
    }
    // already in it the room answers again
    if (client.room == roomId) {
        sendToRoom(*room, clientId, Rules::ROOM_JOIN);
        return;
    }
    if (countPlayers(roomId) >= Rules::MAX_PLAYERS || !Rules::joinable(room->game)) {
        send(clientId, Rules::REJECT);
        return;
    }
    leaveRoom(clientId);
    client.room = roomId;
    _network.setPinned(clientId, true); // a player is never forgotten to make room for a new address
    sendToRoom(*room, clientId, Rules::ROOM_JOIN);
}

template <typename Rules>
void RoomManager<Rules>::leaveRoom(int clientId)
{
    Client &client = _clients[clientId];
    Room<Game> *room = findRoom(client.room);

    if (room != nullptr)
        sendToRoom(*room, clientId, Rules::ROOM_LEAVE);
    if (client.room != -1)
        _network.setPinned(clientId, false);
    client.room = -1;
}

template <typename Rules>
void RoomManager<Rules>::disconnect(int clientId)
{
    leaveRoom(clientId);
    _clients.erase(clientId);
    _network.removeClient(clientId);
}

template <typename Rules>
void RoomManager<Rules>::checkTimeouts()
{
    std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    std::vector<int> timedOut;

    for (const auto &entry : _clients) {
        if (now - entry.second.lastSeen > Rules::TIMEOUT) {
            timedOut.push_back(entry.first);
        }
    }
    for (int clientId : timedOut) {
        disconnect(clientId);
    }
    // NetworkServer forgets lobby clients to make room for new addresses (setPinned): past MAX_CLIENTS,
    // the lobby clients silent for the longest are forgotten here too, so a flood cannot grow this map
    while (_clients.size() > MAX_CLIENTS) {
        auto oldest = _clients.end();

        for (auto it = _clients.begin(); it != _clients.end(); ++it) {
            bool older = oldest == _clients.end() || it->second.lastSeen < oldest->second.lastSeen;

            if (it->second.room == -1 && older)
                oldest = it;
        }
        if (oldest == _clients.end())
            break;
        disconnect(oldest->first);
    }
}

}
