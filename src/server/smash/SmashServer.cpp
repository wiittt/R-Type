/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** SmashServer
*/

#include "server/smash/SmashServer.hpp"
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
        // The game logic will run here, `steps` times, with timer.dt() as delta time
        if (steps > 0) {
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
    for (smashPacket::Packet &packet : _packetsQueue.popAllInQueue()) {
        try {
            handlePacket(packet);
        } catch (const std::exception &) { // NOLINT(bugprone-empty-catch): packet too short, dropped on purpose
        }
    }
}

void SmashServer::handlePacket(smashPacket::Packet &packet)
{
    int clientId = packet.getClientId();
    auto opcode = packet.decodeData<smashPacket::OpCode>();

    if (opcode == smashPacket::OpCode::CONNECT_REQUEST) {
        onConnect(clientId);
        return;
    }
    auto it = _players.find(clientId);
    if (it == _players.end())
        return; // not a player
    it->second.lastSeen = std::chrono::steady_clock::now();
    switch (opcode) {
        case smashPacket::OpCode::DISCONNECT:
            removePlayer(clientId, "left");
            break;
        case smashPacket::OpCode::PLAYER_READY:
            it->second.ready = true;
            break;
        case smashPacket::OpCode::PLAYER_INPUT:
            it->second.buttons = packet.decodeData<uint8_t>();
            break;
        default:
            break;
    }
}

void SmashServer::onConnect(int clientId)
{
    auto it = _players.find(clientId);

    // Already connected: our CONNECT_ACCEPT was lost, send it again
    if (it != _players.end()) {
        it->second.lastSeen = std::chrono::steady_clock::now();
        send(clientId, smashPacket::OpCode::CONNECT_ACCEPT, it->second.slot);
        return;
    }
    std::optional<uint8_t> slot = findFreeSlot();
    if (!slot || _phase != smashPacket::MatchPhase::WAITING) {
        send(clientId, smashPacket::OpCode::CONNECT_REJECT);
        _network.sendPendingPackets(); // before forgetting the client, or the reject is never sent
        _network.removeClient(clientId);
        return;
    }
    _players.emplace(clientId, Player{.slot = *slot});
    send(clientId, smashPacket::OpCode::CONNECT_ACCEPT, *slot);
    std::cout << "Player " << *slot + 1 << " joined\n";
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
    for (const auto &[clientId, player] : _players) {
        packet.setClientId(clientId);
        _packetsQueue.pushToOutQueue(packet);
    }
}

void SmashServer::sendSnapshot()
{
    smashPacket::Snapshot snapshot;

    snapshot.phase = _phase;
    for (const auto &[clientId, player] : _players) {
        snapshot.players.push_back({.slot = player.slot});
    }

    smashPacket::Packet packet;
    packet.encodeAndPushData(smashPacket::OpCode::SNAPSHOT);
    smashPacket::writeSnapshot(packet, snapshot);
    sendToAll(packet);
}

// Players

std::optional<uint8_t> SmashServer::findFreeSlot() const
{
    for (uint8_t slot = 0; slot < MAX_PLAYERS; ++slot) {
        bool used = false;
        for (const auto &[clientId, player] : _players) {
            if (player.slot == slot) {
                used = true;
            }
        }
        if (!used) {
            return slot;
        }
    }
    return std::nullopt;
}

void SmashServer::removePlayer(int clientId, const char *reason)
{
    auto it = _players.find(clientId);

    if (it == _players.end()) {
        return;
    }
    uint8_t slot = it->second.slot;

    _players.erase(it);
    _network.removeClient(clientId);
    std::cout << "Player " << slot + 1 << " " << reason << "\n";

    smashPacket::Packet packet;
    packet.encodeAndPushData(smashPacket::OpCode::PLAYER_LEFT);
    packet.encodeAndPushData(slot);
    sendToAll(packet);
}

void SmashServer::checkTimeouts()
{
    auto now = std::chrono::steady_clock::now();
    std::vector<int> timedOut;

    for (const auto &[clientId, player] : _players) {
        if (now - player.lastSeen > TIMEOUT) {
            timedOut.push_back(clientId);
        }
    }
    for (int clientId : timedOut) {
        removePlayer(clientId, "timed out");
    }
}