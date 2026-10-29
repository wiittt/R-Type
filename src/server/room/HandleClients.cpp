/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** HandleClients
*/

#include <iostream>
#include <memory>
#include <vector>
#include "server/room/RoomManager.hpp"

// Clients in the lobby and in the rooms

void RoomManager::createRoom(int clientId)
{
    // already in a room: the client did not get the answer and asks again
    if (_clients[clientId].room != -1) {
        joinRoom(clientId, static_cast<uint8_t>(_clients[clientId].room));
        return;
    }
    int roomId = findFreeRoomId();

    if (roomId == -1) {
        send(clientId, smashPacket::OpCode::CONNECT_REJECT);
        return;
    }
    _rooms.push_back(std::make_unique<Room>(static_cast<uint8_t>(roomId), _packetsQueue, _network));
    std::cout << "Room " << roomId << " created\n";
    joinRoom(clientId, static_cast<uint8_t>(roomId));
}

// The room answers CONNECT_ACCEPT with the slot, or CONNECT_REJECT
void RoomManager::joinRoom(int clientId, uint8_t roomId)
{
    Client &client = _clients[clientId];
    Room *room = findRoom(roomId);

    if (room == nullptr) {
        send(clientId, smashPacket::OpCode::CONNECT_REJECT);
        return;
    }
    // already in it: the room sends CONNECT_ACCEPT again
    if (client.room == roomId) {
        sendToRoom(*room, clientId, smashPacket::OpCode::CONNECT_REQUEST);
        return;
    }
    if (countPlayers(roomId) >= SmashServer::MAX_PLAYERS || room->server.getPhase() != smashPacket::MatchPhase::WAITING) {
        send(clientId, smashPacket::OpCode::CONNECT_REJECT);
        return;
    }
    leaveRoom(clientId);
    client.room = roomId;
    sendToRoom(*room, clientId, smashPacket::OpCode::CONNECT_REQUEST);
}

void RoomManager::leaveRoom(int clientId)
{
    Client &client = _clients[clientId];
    Room *room = findRoom(client.room);

    if (room != nullptr)
        sendToRoom(*room, clientId, smashPacket::OpCode::DISCONNECT);
    client.room = -1;
}

void RoomManager::disconnect(int clientId)
{
    leaveRoom(clientId);
    _clients.erase(clientId);
    _network.removeClient(clientId);
}

void RoomManager::checkTimeouts()
{
    std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    std::vector<int> timedOut;

    for (const auto &entry : _clients) {
        if (now - entry.second.lastSeen > TIMEOUT) {
            timedOut.push_back(entry.first);
        }
    }
    for (int clientId : timedOut) {
        disconnect(clientId);
    }
}
