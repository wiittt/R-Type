/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** ClientMessages
*/

#include "client/ClientMessages.hpp"
#include "engine/network/NetworkClient.hpp"
#include "protocol/Protocol.hpp"

using engine::net::Packet;
using smashPacket::OpCode;

// a packet that only contains its opcode
static Packet makePacket(OpCode opcode)
{
    Packet packet;

    packet.encodeAndPushData(opcode);
    return packet;
}

void sendConnectRequest(engine::net::NetworkClient &network)
{
    network.send(makePacket(OpCode::CONNECT_REQUEST));
}

void sendCreateRoom(engine::net::NetworkClient &network)
{
    network.send(makePacket(OpCode::CREATE_ROOM));
}

void sendJoinRoom(engine::net::NetworkClient &network, uint8_t roomId)
{
    Packet packet = makePacket(OpCode::JOIN_ROOM);

    packet.encodeAndPushData(roomId);
    network.send(packet);
}

void sendReady(engine::net::NetworkClient &network, uint8_t skin)
{
    Packet packet = makePacket(OpCode::PLAYER_READY);

    packet.encodeAndPushData(skin);
    network.send(packet);
}

void sendInput(engine::net::NetworkClient &network, uint8_t buttons)
{
    Packet packet = makePacket(OpCode::PLAYER_INPUT);

    packet.encodeAndPushData(buttons);
    network.send(packet);
}

void sendDisconnect(engine::net::NetworkClient &network)
{
    network.send(makePacket(OpCode::DISCONNECT));
}