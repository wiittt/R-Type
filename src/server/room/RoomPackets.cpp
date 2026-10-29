/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** RoomPackets
*/

#include <deque>
#include <exception>
#include <vector>
#include "server/room/RoomManager.hpp"

// Received packets

void RoomManager::handlePackets()
{
    std::deque<smashPacket::Packet> packets = _packetsQueue.popAllInQueue();

    for (smashPacket::Packet &packet : packets) {
        try {
            handlePacket(packet);
        } catch (const std::exception &) {
        }
    }
}

void RoomManager::handlePacket(smashPacket::Packet &packet)
{
    int clientId = packet.getClientId();
    smashPacket::OpCode opcode = packet.decodeData<smashPacket::OpCode>();
    Client &client = _clients[clientId]; // any packet makes the client known

    client.lastSeen = std::chrono::steady_clock::now();
    switch (opcode) {
        case smashPacket::OpCode::CONNECT_REQUEST:
        case smashPacket::OpCode::LIST_ROOMS:
            sendRoomList(clientId);
            break;
        case smashPacket::OpCode::CREATE_ROOM:
            createRoom(clientId);
            break;
        case smashPacket::OpCode::JOIN_ROOM:
            joinRoom(clientId, packet.decodeData<uint8_t>());
            break;
        case smashPacket::OpCode::LEAVE_ROOM:
            leaveRoom(clientId);
            sendRoomList(clientId);
            break;
        case smashPacket::OpCode::DISCONNECT:
            disconnect(clientId);
            break;
        default: {
            // game packet: for the room of the client, read again from the opcode
            Room *room = findRoom(client.room);

            if (room != nullptr) {
                packet.resetOffset();
                room->queue.pushToInQueue(packet);
            }
            break;
        }
    }
}

// Sent packets

void RoomManager::send(int clientId, smashPacket::OpCode opcode)
{
    smashPacket::Packet packet(clientId);

    packet.encodeAndPushData(opcode);
    _packetsQueue.pushToOutQueue(packet);
}

void RoomManager::sendRoomList(int clientId)
{
    std::vector<smashPacket::RoomInfo> rooms;
    smashPacket::Packet packet(clientId);

    for (const auto &room : _rooms) {
        smashPacket::RoomInfo info;

        info.id = room->id;
        info.players = countPlayers(room->id);
        info.phase = room->server.getPhase();
        rooms.push_back(info);
    }
    packet.encodeAndPushData(smashPacket::OpCode::ROOM_LIST);
    smashPacket::writeRoomList(packet, rooms);
    _packetsQueue.pushToOutQueue(packet);
}

// A packet made by the manager, as if the client had sent it to the room
void RoomManager::sendToRoom(Room &room, int clientId, smashPacket::OpCode opcode)
{
    smashPacket::Packet packet(clientId);

    packet.encodeAndPushData(opcode);
    room.queue.pushToInQueue(packet);
}
