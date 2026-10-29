/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** HandlePlayers
*/

#include <iostream>
#include <vector>
#include "server/smash/SmashServer.hpp"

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

uint8_t SmashServer::slotOf(std::size_t entity) const
{
    for (const auto &entry : _players) {
        if (entry.second.entity == entity)
            return entry.second.slot;
    }
    return smashPacket::NO_SLOT;
}

void SmashServer::removePlayer(int clientId, const char *reason)
{
    if (_players.count(clientId) == 0) {
        return;
    }
    uint8_t slot = _players[clientId].slot;

    endAttack(_players[clientId]);
    removeProjectiles(_players[clientId].entity);
    _registry.kill_entity(registry::entity_from_index(_players[clientId].entity));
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
