/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Protocol
*/

#include "blastgrid/Protocol.hpp"
#include <algorithm>
#include <stdexcept>

void blastPacket::writeSnapshot(engine::net::Packet &packet, const Snapshot &snapshot)
{
    uint8_t entityCount = static_cast<uint8_t>(std::min<std::size_t>(snapshot.entities.size(), MAX_ENTITIES));

    packet.encodeAndPushData(snapshot.phase);
    packet.encodeAndPushData(snapshot.round);
    packet.encodeAndPushData(snapshot.winner);
    packet.encodeAndPushData(snapshot.timeLeft);
    packet.encodeAndPushData(snapshot.width);
    packet.encodeAndPushData(snapshot.height);

    packet.encodeAndPushData(static_cast<uint8_t>(snapshot.players.size()));
    for (const PlayerInfo &player : snapshot.players) {
        packet.encodeAndPushData(player.slot);
        packet.encodeAndPushData(player.alive);
        packet.encodeAndPushData(player.wins);
        packet.encodeAndPushData(player.bombs);
        packet.encodeAndPushData(player.range);
        packet.encodeAndPushData(player.speed);
    }

    for (std::size_t i = 0; i < static_cast<std::size_t>(snapshot.width) * snapshot.height; ++i)
        packet.encodeAndPushData(i < snapshot.tiles.size() ? snapshot.tiles[i] : uint8_t{0});

    packet.encodeAndPushData(entityCount);
    for (std::size_t i = 0; i < entityCount; ++i) {
        const EntityInfo &entity = snapshot.entities[i];

        packet.encodeAndPushData(entity.id);
        packet.encodeAndPushData(entity.type);
        packet.encodeAndPushData(entity.slot);
        packet.encodeAndPushData(entity.state);
        packet.encodeAndPushData(entity.facing);
        packet.encodeAndPushData(entity.x);
        packet.encodeAndPushData(entity.y);
    }
}

blastPacket::Snapshot blastPacket::readSnapshot(engine::net::Packet &packet)
{
    Snapshot snapshot;

    snapshot.phase = packet.decodeData<Phase>();
    snapshot.round = packet.decodeData<uint8_t>();
    snapshot.winner = packet.decodeData<uint8_t>();
    snapshot.timeLeft = packet.decodeData<uint16_t>();
    snapshot.width = packet.decodeData<uint8_t>();
    snapshot.height = packet.decodeData<uint8_t>();
    if (snapshot.width > MAX_GRID_WIDTH || snapshot.height > MAX_GRID_HEIGHT)
        throw std::runtime_error("Snapshot: grid too big");

    snapshot.players.resize(packet.decodeData<uint8_t>());
    for (PlayerInfo &player : snapshot.players) {
        player.slot = packet.decodeData<uint8_t>();
        player.alive = packet.decodeData<uint8_t>();
        player.wins = packet.decodeData<uint8_t>();
        player.bombs = packet.decodeData<uint8_t>();
        player.range = packet.decodeData<uint8_t>();
        player.speed = packet.decodeData<uint8_t>();
    }

    snapshot.tiles.resize(static_cast<std::size_t>(snapshot.width) * snapshot.height);
    for (uint8_t &tile : snapshot.tiles)
        tile = packet.decodeData<uint8_t>();

    snapshot.entities.resize(packet.decodeData<uint8_t>());
    for (EntityInfo &entity : snapshot.entities) {
        entity.id = packet.decodeData<uint32_t>();
        entity.type = packet.decodeData<EntityType>();
        entity.slot = packet.decodeData<uint8_t>();
        entity.state = packet.decodeData<EntityState>();
        entity.facing = packet.decodeData<Direction>();
        entity.x = packet.decodeData<float>();
        entity.y = packet.decodeData<float>();
    }
    return snapshot;
}

void blastPacket::writeRoomList(engine::net::Packet &packet, const std::vector<RoomInfo> &rooms)
{
    packet.encodeAndPushData(static_cast<uint8_t>(rooms.size()));
    for (const RoomInfo &room : rooms) {
        packet.encodeAndPushData(room.id);
        packet.encodeAndPushData(room.players);
        packet.encodeAndPushData(room.phase);
    }
}

std::vector<blastPacket::RoomInfo> blastPacket::readRoomList(engine::net::Packet &packet)
{
    std::vector<RoomInfo> rooms(packet.decodeData<uint8_t>());

    for (RoomInfo &room : rooms) {
        room.id = packet.decodeData<uint8_t>();
        room.players = packet.decodeData<uint8_t>();
        room.phase = packet.decodeData<Phase>();
    }
    return rooms;
}
