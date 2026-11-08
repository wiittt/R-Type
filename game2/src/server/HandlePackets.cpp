/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** HandlePackets
*/

#include <exception>
#include <iostream>
#include "blastgrid/BlastServer.hpp"

namespace blastgrid {

using blastPacket::OpCode;
using blastPacket::Phase;

void BlastServer::handlePackets()
{
    for (engine::net::Packet &packet : _roomQueue.popAllInQueue()) {
        try {
            handlePacket(packet);
        } catch (const std::exception &) {
        }
    }
}

void BlastServer::handlePacket(engine::net::Packet &packet)
{
    int clientId = packet.getClientId();
    OpCode opcode = packet.decodeData<OpCode>();

    if (opcode == OpCode::CONNECT_REQUEST) {
        onConnect(clientId);
        return;
    }
    auto found = _players.find(clientId);

    if (found == _players.end())
        return;
    Player &player = found->second;

    switch (opcode) {
        case OpCode::DISCONNECT:
            removePlayer(clientId, "left");
            break;
        case OpCode::PLAYER_READY:
            if (_phase == Phase::WAITING)
                player.ready = true;
            break;
        case OpCode::PLAYER_INPUT:
            if (player.lastInputSequence
                && !engine::net::isNewerSequence(packet.getSequence(), *player.lastInputSequence))
                break;
            player.buttons = packet.decodeData<uint8_t>();
            player.lastInputSequence = packet.getSequence();
            break;
        default:
            break;
    }
}

void BlastServer::onConnect(int clientId)
{
    auto found = _players.find(clientId);

    if (found != _players.end()) {
        send(clientId, OpCode::CONNECT_ACCEPT, found->second.slot);
        return;
    }
    int slot = findFreeSlot();

    if (slot == -1 || _phase != Phase::WAITING) {
        engine::net::Packet refused(clientId);

        refused.encodeAndPushData(OpCode::DISCONNECT);
        _roomQueue.pushToOutQueue(refused);
        send(clientId, OpCode::CONNECT_REJECT);
        return;
    }
    Player player;

    player.slot = static_cast<uint8_t>(slot);
    resetPlayer(player);
    player.entity = spawnPlayer(player.slot);
    _players[clientId] = player;
    send(clientId, OpCode::CONNECT_ACCEPT, player.slot);
    std::cout << "Player " << slot + 1 << " joined\n";
}

void BlastServer::removePlayer(int clientId, const char *reason)
{
    auto found = _players.find(clientId);

    if (found == _players.end())
        return;
    uint8_t slot = found->second.slot;

    _registry.kill_entity(registry::entity_from_index(found->second.entity));
    _players.erase(found);
    std::cout << "Player " << slot + 1 << " " << reason << "\n";

    engine::net::Packet packet;
    packet.encodeAndPushData(OpCode::PLAYER_LEFT);
    packet.encodeAndPushData(slot);
    sendToAll(packet);
}

int BlastServer::findFreeSlot() const
{
    for (int slot = 0; slot < MAX_PLAYERS; ++slot) {
        bool used = false;

        for (const auto &entry : _players) {
            if (entry.second.slot == slot)
                used = true;
        }
        if (!used)
            return slot;
    }
    return -1;
}

}
