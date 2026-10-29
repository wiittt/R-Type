/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** HandlePackets
*/

#include <deque>
#include <exception>
#include <iostream>
#include "server/smash/SmashServer.hpp"

// Received packets

void SmashServer::handlePackets()
{
    std::deque<smashPacket::Packet> packets = _packetsQueue.popAllInQueue();

    for (smashPacket::Packet &packet : packets) {
        try {
            handlePacket(packet);
        } catch (const std::exception &) {
        }
    }
}

void SmashServer::handlePacket(smashPacket::Packet &packet)
{
    int clientId = packet.getClientId();
    smashPacket::OpCode opcode = packet.decodeData<smashPacket::OpCode>();

    if (opcode == smashPacket::OpCode::CONNECT_REQUEST) {
        onConnect(clientId);
        return;
    }
    if (_players.count(clientId) == 0) {
        return; // not a player
    }
    Player &player = _players[clientId];

    player.lastSeen = std::chrono::steady_clock::now();
    switch (opcode) {
        case smashPacket::OpCode::DISCONNECT:
            removePlayer(clientId, "left");
            break;
        case smashPacket::OpCode::PLAYER_READY:
            player.ready = true;
            break;
        case smashPacket::OpCode::PLAYER_INPUT:
            player.buttons = packet.decodeData<uint8_t>();
            break;
        default:
            break;
    }
}

void SmashServer::onConnect(int clientId)
{
    if (_players.count(clientId) != 0) {
        Player &player = _players[clientId];

        player.lastSeen = std::chrono::steady_clock::now();
        send(clientId, smashPacket::OpCode::CONNECT_ACCEPT, player.slot);
        return;
    }
    int slot = findFreeSlot();
    if (slot == -1 || _phase != smashPacket::MatchPhase::WAITING) {
        send(clientId, smashPacket::OpCode::CONNECT_REJECT);
        _network.sendPendingPackets();
        _network.removeClient(clientId);
        return;
    }
    Player player;

    player.slot = static_cast<uint8_t>(slot);
    player.entity = spawnCharacter(player.slot);
    _players[clientId] = player;
    send(clientId, smashPacket::OpCode::CONNECT_ACCEPT, player.slot);
    std::cout << "Player " << slot + 1 << " joined\n";
}
