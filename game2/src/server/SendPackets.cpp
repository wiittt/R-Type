/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** SendPackets
*/

#include "blastgrid/BlastServer.hpp"
#include "engine/ecs/zipper_iterator.hpp"

namespace blastgrid {

using blastPacket::EntityInfo;
using blastPacket::EntityState;
using blastPacket::EntityType;
using blastPacket::OpCode;

static_assert(static_cast<int>(tile_kind::floor) == static_cast<int>(blastPacket::Tile::FLOOR)
    && static_cast<int>(tile_kind::wall) == static_cast<int>(blastPacket::Tile::WALL)
    && static_cast<int>(tile_kind::crate) == static_cast<int>(blastPacket::Tile::CRATE)
    && static_cast<int>(tile_kind::bomb_up) == static_cast<int>(blastPacket::Tile::BOMB_UP)
    && static_cast<int>(tile_kind::fire_up) == static_cast<int>(blastPacket::Tile::FIRE_UP)
    && static_cast<int>(tile_kind::speed_up) == static_cast<int>(blastPacket::Tile::SPEED_UP),
    "the tiles of the game and of the protocol must have the same values");

void BlastServer::send(int clientId, OpCode opcode)
{
    engine::net::Packet packet(clientId);

    packet.encodeAndPushData(opcode);
    _network.send(packet);
}

void BlastServer::send(int clientId, OpCode opcode, uint8_t data)
{
    engine::net::Packet packet(clientId);

    packet.encodeAndPushData(opcode);
    packet.encodeAndPushData(data);
    _network.send(packet);
}

void BlastServer::sendToAll(engine::net::Packet packet)
{
    for (const auto &entry : _players) {
        packet.setClientId(entry.first);
        _network.send(packet);
    }
}

void BlastServer::sendSnapshot()
{
    const board &grid = _registry.get_resource<board>();
    const auto &cells = _registry.get_components<cell>();
    const auto &fuses = _registry.get_components<fuse>();
    const auto &flames = _registry.get_components<flame>();
    const auto &movers = _registry.get_components<mover>();
    blastPacket::Snapshot snapshot;

    snapshot.phase = _phase;
    snapshot.round = _round;
    snapshot.winner = _winner;
    snapshot.timeLeft = timeLeft();
    snapshot.width = static_cast<uint8_t>(grid.width);
    snapshot.height = static_cast<uint8_t>(grid.height);
    for (tile_kind kind : grid.tiles)
        snapshot.tiles.push_back(static_cast<uint8_t>(kind));
    for (auto &&[id, spot, fire] : indexed_zipper(cells, flames))
        snapshot.tiles[static_cast<std::size_t>(spot.row * grid.width + spot.col)] |= blastPacket::FLAME_FLAG;

    for (auto &&[id, spot, bomb] : indexed_zipper(cells, fuses)) {
        EntityInfo info;

        info.id = static_cast<uint32_t>(id);
        info.type = EntityType::BOMB;
        info.slot = bomb.owner;
        info.state = bomb.time_left < BLINK_TIME ? EntityState::BLINK : EntityState::IDLE;
        info.x = static_cast<float>(spot.col) * blastPacket::TILE_SIZE;
        info.y = static_cast<float>(spot.row) * blastPacket::TILE_SIZE;
        snapshot.entities.push_back(info);
    }
    for (const auto &entry : _players) {
        const Player &player = entry.second;
        blastPacket::PlayerInfo info;

        info.slot = player.slot;
        info.alive = player.alive ? 1 : 0;
        info.wins = player.wins;
        info.bombs = static_cast<uint8_t>(player.bombs);
        info.range = static_cast<uint8_t>(player.range);
        info.speed = static_cast<uint8_t>(player.speed);
        snapshot.players.push_back(info);
        if (!player.alive)
            continue;
        const mover &move = *movers[player.entity];
        EntityInfo character;
        float col = static_cast<float>(move.from.col) + static_cast<float>(move.to.col - move.from.col) * move.progress;
        float row = static_cast<float>(move.from.row) + static_cast<float>(move.to.row - move.from.row) * move.progress;

        character.id = static_cast<uint32_t>(player.entity);
        character.type = EntityType::PLAYER;
        character.slot = player.slot;
        character.state = move.idle() ? EntityState::IDLE : EntityState::WALK;
        character.facing = player.facing;
        character.x = col * blastPacket::TILE_SIZE;
        character.y = row * blastPacket::TILE_SIZE;
        snapshot.entities.push_back(character);
    }

    engine::net::Packet packet;
    packet.encodeAndPushData(OpCode::SNAPSHOT);
    blastPacket::writeSnapshot(packet, snapshot);
    sendToAll(packet);
}

}
