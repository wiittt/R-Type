/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** SmashServer
*/

#include "server/smash/SmashServer.hpp"
#include <deque>
#include <iostream>
#include <vector>
#include "engine/ecs/timer.hpp"

SmashServer::SmashServer(PacketsQueue<smashPacket::Packet> &packetsQueue, NetworkServer &network)
    : _packetsQueue(packetsQueue), _network(network)
{
}

// Game loop

void SmashServer::run()
{
    fixed_timestep timer; // 60 ticks per second

    while (_running) {
        handlePackets();
        checkTimeouts();
        int steps = timer.advance();
        if (steps > 0) {
            // game logic
            sendSnapshot();
        }
        _network.sendPendingPackets();
        timer.sleep();
    }
}

void SmashServer::stop()
{
    _running = false;
}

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
    _players[clientId] = player;
    send(clientId, smashPacket::OpCode::CONNECT_ACCEPT, player.slot);
    std::cout << "Player " << slot + 1 << " joined\n";
}

// Sent packets

void SmashServer::send(int clientId, smashPacket::OpCode opcode)
{
    smashPacket::Packet packet(clientId);

    packet.encodeAndPushData(opcode);
    _packetsQueue.pushToOutQueue(packet);
}

void SmashServer::send(int clientId, smashPacket::OpCode opcode, uint8_t data)
{
    smashPacket::Packet packet(clientId);

    packet.encodeAndPushData(opcode);
    packet.encodeAndPushData(data);
    _packetsQueue.pushToOutQueue(packet);
}

void SmashServer::sendToAll(smashPacket::Packet packet)
{
    for (const auto &entry : _players) {
        packet.setClientId(entry.first);
        _packetsQueue.pushToOutQueue(packet);
    }
}

void SmashServer::sendSnapshot()
{
    smashPacket::Snapshot snapshot;

    snapshot.phase = _phase;
    for (const auto &entry : _players) {
        smashPacket::PlayerInfo info;

        info.slot = entry.second.slot;
        snapshot.players.push_back(info);
    }

    smashPacket::Packet packet;
    packet.encodeAndPushData(smashPacket::OpCode::SNAPSHOT);
    smashPacket::writeSnapshot(packet, snapshot);
    sendToAll(packet);
}

// Players

// The first slot that no connected player uses or -1 if the server is full
int SmashServer::findFreeSlot() const
{
    for (int slot = 0; slot < MAX_PLAYERS; ++slot) {
        bool used = false;

        for (const auto &entry : _players) {
            if (entry.second.slot == slot) {
                used = true;
            }
        }
        if (!used) {
            return slot;
        }
    }
    return -1;
}

void SmashServer::removePlayer(int clientId, const char *reason)
{
    if (_players.count(clientId) == 0) {
        return;
    }
    uint8_t slot = _players[clientId].slot;

    _players.erase(clientId);
    _network.removeClient(clientId);
    std::cout << "Player " << slot + 1 << " " << reason << "\n";

    smashPacket::Packet packet;
    packet.encodeAndPushData(smashPacket::OpCode::PLAYER_LEFT);
    packet.encodeAndPushData(slot);
    sendToAll(packet);
}

void SmashServer::checkTimeouts()
{
    std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    std::vector<int> timedOut;
    for (const auto &entry : _players) {
        if (now - entry.second.lastSeen > TIMEOUT) {
            timedOut.push_back(entry.first);
        }
    }
    for (int clientId : timedOut) {
        removePlayer(clientId, "timed out");
    }
}
