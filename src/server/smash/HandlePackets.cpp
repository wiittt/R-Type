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

// The skin after PLAYER_READY is optional: without it, or if it is not a known skin, the player keeps the
// one it had. It can only change before the match, not during the countdown or the fight.
static void readSkin(Player &player, engine::net::Packet &packet, smashPacket::MatchPhase phase)
{
    if (packet.getOffset() >= packet.getData().size() || phase != smashPacket::MatchPhase::WAITING)
        return;
    uint8_t skin = packet.decodeData<uint8_t>();

    if (skin < smashPacket::SKIN_COUNT)
        player.skin = skin;
}

void SmashServer::handlePackets()
{
    std::deque<engine::net::Packet> packets = _roomQueue.popAllInQueue();

    for (engine::net::Packet &packet : packets) {
        try {
            handlePacket(packet);
        } catch (const std::exception &) {
        }
    }
}

void SmashServer::handlePacket(engine::net::Packet &packet)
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

    switch (opcode) {
        case smashPacket::OpCode::DISCONNECT:
            removePlayer(clientId, "left");
            break;
        case smashPacket::OpCode::PLAYER_READY:
            readSkin(player, packet, _phase);
            player.ready = true;
            break;
        case smashPacket::OpCode::PLAYER_INPUT:
            // UDP can reorder or duplicate: an old input must not replace a newer one
            if (player.lastInputSequence && !engine::net::isNewerSequence(packet.getSequence(), *player.lastInputSequence))
                break;
            player.buttons = packet.decodeData<uint8_t>();
            player.lastInputSequence = packet.getSequence();
            break;
        default:
            break;
    }
}

void SmashServer::onConnect(int clientId)
{
    if (_players.count(clientId) != 0) {
        send(clientId, smashPacket::OpCode::CONNECT_ACCEPT, _players[clientId].slot);
        return;
    }
    int slot = findFreeSlot();
    if (slot == -1 || _phase != smashPacket::MatchPhase::WAITING) {
        // The RoomManager let it in, but the match started meanwhile: it must put the client back in the lobby
        engine::net::Packet refused(clientId);

        refused.encodeAndPushData(smashPacket::OpCode::DISCONNECT); // SmashRoomRules::ROOM_LEAVE
        _roomQueue.pushToOutQueue(refused);
        send(clientId, smashPacket::OpCode::CONNECT_REJECT);
        return;
    }
    Player player;

    player.slot = static_cast<uint8_t>(slot);
    player.entity = spawnCharacter(player.slot);
    _players[clientId] = player;
    send(clientId, smashPacket::OpCode::CONNECT_ACCEPT, player.slot);
    std::cout << "Player " << slot + 1 << " joined\n";
}
