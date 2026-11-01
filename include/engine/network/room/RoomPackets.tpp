/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** RoomManager received and sent packets (included by RoomManager.hpp)
*/

#pragma once

#include <deque>
#include <exception>
#include <vector>
#include "engine/network/room/RoomManager.hpp"

namespace engine::net {

// Received packets

template <typename Rules>
void RoomManager<Rules>::handlePackets()
{
    std::deque<Packet> packets = _network.receiveAll();

    for (Packet &packet : packets) {
        try {
            handlePacket(packet);
        } catch (const std::exception &) {
        }
    }
}

template <typename Rules>
void RoomManager<Rules>::handlePacket(Packet &packet)
{
    int clientId = packet.getClientId();
    uint8_t opcode = packet.decodeData<uint8_t>();
    Client &client = _clients[clientId]; // any packet makes the client known

    client.lastSeen = std::chrono::steady_clock::now();
    switch (opcode) {
        case Rules::CONNECT:
        case Rules::LIST_ROOMS:
            sendRoomList(clientId);
            break;
        case Rules::CREATE_ROOM:
            createRoom(clientId);
            break;
        case Rules::JOIN_ROOM:
            joinRoom(clientId, packet.decodeData<uint8_t>());
            break;
        case Rules::LEAVE_ROOM:
            leaveRoom(clientId);
            sendRoomList(clientId);
            break;
        case Rules::DISCONNECT:
            disconnect(clientId);
            break;
        default: {
            // game packet: for the room of the client, read again from the opcode
            Room<Game> *room = findRoom(client.room);

            if (room != nullptr) {
                packet.resetOffset();
                room->queue.pushToInQueue(packet);
            }
            break;
        }
    }
}

// Sent packets

template <typename Rules>
void RoomManager<Rules>::send(int clientId, uint8_t opcode)
{
    Packet packet(clientId);

    packet.encodeAndPushData(opcode);
    _network.send(packet);
}

template <typename Rules>
void RoomManager<Rules>::sendRoomList(int clientId)
{
    std::vector<typename Rules::RoomInfo> rooms;
    Packet packet(clientId);

    for (const auto &room : _rooms)
        rooms.push_back(Rules::roomInfo(room->id, countPlayers(room->id), room->game));
    packet.encodeAndPushData(Rules::ROOM_LIST);
    Rules::writeRoomList(packet, rooms);
    _network.send(packet);
}

// A packet made by the manager, as if the client had sent it to the room
template <typename Rules>
void RoomManager<Rules>::sendToRoom(Room<Game> &room, int clientId, uint8_t opcode)
{
    Packet packet(clientId);

    packet.encodeAndPushData(opcode);
    room.queue.pushToInQueue(packet);
}

}
