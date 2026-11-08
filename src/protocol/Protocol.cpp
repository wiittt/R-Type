/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Protocol
*/

#include "protocol/Protocol.hpp"
#include <algorithm>

void smashPacket::writeSnapshot(engine::net::Packet &packet, const Snapshot &snapshot)
{
    // More than MAX_ENTITIES wouldn't fit in one UDP packet
    uint8_t entityCount = static_cast<uint8_t>(std::min<std::size_t>(snapshot.entities.size(), MAX_ENTITIES));

    packet.encodeAndPushData(snapshot.phase);
    packet.encodeAndPushData(snapshot.round);
    packet.encodeAndPushData(snapshot.winner);
    packet.encodeAndPushData(snapshot.timeLeft);

    packet.encodeAndPushData(static_cast<uint8_t>(snapshot.players.size()));
    for (const PlayerInfo &player : snapshot.players) {
        packet.encodeAndPushData(player.slot);
        packet.encodeAndPushData(player.lives);
        packet.encodeAndPushData(player.damage);
        packet.encodeAndPushData(player.wins);
        packet.encodeAndPushData(player.skin);
        packet.encodeAndPushData(player.heldItem);
    }

    packet.encodeAndPushData(entityCount);
    for (std::size_t i = 0; i < entityCount; ++i) {
        const EntityInfo &entity = snapshot.entities[i];

        packet.encodeAndPushData(entity.id);
        packet.encodeAndPushData(entity.type);
        packet.encodeAndPushData(entity.slot);
        packet.encodeAndPushData(entity.state);
        packet.encodeAndPushData(entity.facingLeft);
        packet.encodeAndPushData(entity.x);
        packet.encodeAndPushData(entity.y);
        packet.encodeAndPushData(entity.width);
        packet.encodeAndPushData(entity.height);
    }
}

smashPacket::Snapshot smashPacket::readSnapshot(engine::net::Packet &packet)
{
    Snapshot snapshot;

    snapshot.phase = packet.decodeData<MatchPhase>();
    snapshot.round = packet.decodeData<uint8_t>();
    snapshot.winner = packet.decodeData<uint8_t>();
    snapshot.timeLeft = packet.decodeData<uint16_t>();

    snapshot.players.resize(packet.decodeData<uint8_t>());
    for (PlayerInfo &player : snapshot.players) {
        player.slot = packet.decodeData<uint8_t>();
        player.lives = packet.decodeData<uint8_t>();
        player.damage = packet.decodeData<uint16_t>();
        player.wins = packet.decodeData<uint8_t>();
        player.skin = packet.decodeData<uint8_t>();
        player.heldItem = packet.decodeData<uint8_t>();
    }

    snapshot.entities.resize(packet.decodeData<uint8_t>());
    for (EntityInfo &entity : snapshot.entities) {
        entity.id = packet.decodeData<uint32_t>();
        entity.type = packet.decodeData<EntityType>();
        entity.slot = packet.decodeData<uint8_t>();
        entity.state = packet.decodeData<EntityState>();
        entity.facingLeft = packet.decodeData<uint8_t>();
        entity.x = packet.decodeData<float>();
        entity.y = packet.decodeData<float>();
        entity.width = packet.decodeData<uint16_t>();
        entity.height = packet.decodeData<uint16_t>();
    }
    return snapshot;
}

void smashPacket::writeRoomList(engine::net::Packet &packet, const std::vector<RoomInfo> &rooms)
{
    packet.encodeAndPushData(static_cast<uint8_t>(rooms.size()));
    for (const RoomInfo &room : rooms) {
        packet.encodeAndPushData(room.id);
        packet.encodeAndPushData(room.players);
        packet.encodeAndPushData(room.phase);
    }
}

std::vector<smashPacket::RoomInfo> smashPacket::readRoomList(engine::net::Packet &packet)
{
    std::vector<RoomInfo> rooms(packet.decodeData<uint8_t>());

    for (RoomInfo &room : rooms) {
        room.id = packet.decodeData<uint8_t>();
        room.players = packet.decodeData<uint8_t>();
        room.phase = packet.decodeData<MatchPhase>();
    }
    return rooms;
}
