/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** ClientNetwork
*/

#include <exception>
#include <unordered_set>
#include <vector>
#include "blastgrid/client/BlastClient.hpp"
#include "engine/components/components.hpp"

namespace blastgrid {

using blastPacket::Direction;
using blastPacket::EntityInfo;
using blastPacket::EntityState;
using blastPacket::EntityType;
using blastPacket::OpCode;
using blastPacket::Phase;
using blastPacket::Tile;

namespace {

constexpr float BOMB_SIZE = 32.F;
constexpr float ITEM_SIZE = 24.F;

component::colors rgb(uint8_t r, uint8_t g, uint8_t b)
{
    return component::colors{.r = r, .g = g, .b = b, .a = 255};
}

component::sprite tileSprite(uint8_t tile, bool alternate)
{
    component::sprite look;

    look.display_size = vec2{blastPacket::TILE_SIZE, blastPacket::TILE_SIZE};
    switch (static_cast<Tile>(tile & blastPacket::TILE_MASK)) {
        case Tile::WALL:
            look.color = rgb(108, 112, 128);
            break;
        case Tile::CRATE:
            look.color = rgb(156, 108, 62);
            break;
        default:
            look.color = alternate ? rgb(52, 60, 72) : rgb(46, 54, 66);
            break;
    }
    if ((tile & blastPacket::FLAME_FLAG) != 0)
        look.color = rgb(250, 140, 40);
    return look;
}

component::sprite itemSprite(uint8_t tile)
{
    component::sprite look;

    look.display_size = vec2{ITEM_SIZE, ITEM_SIZE};
    look.layer = 1;
    look.visible = (tile & blastPacket::FLAME_FLAG) == 0;
    switch (static_cast<Tile>(tile & blastPacket::TILE_MASK)) {
        case Tile::BOMB_UP:
            look.color = rgb(90, 110, 250);
            break;
        case Tile::FIRE_UP:
            look.color = rgb(240, 70, 50);
            break;
        case Tile::SPEED_UP:
            look.color = rgb(80, 220, 120);
            break;
        default:
            look.visible = false;
            break;
    }
    return look;
}

vec2 positionOf(const EntityInfo &info)
{
    float inset = info.type == EntityType::BOMB ? (blastPacket::TILE_SIZE - BOMB_SIZE) / 2.F : 0.F;

    return vec2{info.x + inset, info.y + inset};
}

}

void BlastClient::updateConnection(float dt)
{
    _retryTimer -= dt;
    if (_connection == Connection::IN_ROOM) {
        _silence += dt;
        if (_silence > CONNECTION_LOST_DELAY) {
            backToLobby("Connection lost, reconnecting...");
            return;
        }
        if (_ready && _snapshot && _snapshot->phase == Phase::WAITING && _retryTimer <= 0.F) {
            sendMessage(OpCode::PLAYER_READY);
            _retryTimer = RETRY_DELAY;
        }
        return;
    }
    if (_retryTimer > 0.F)
        return;
    _retryTimer = RETRY_DELAY;
    if (_connection == Connection::CONNECTING)
        sendMessage(OpCode::CONNECT_REQUEST);
    else if (_roomToJoin)
        sendMessage(OpCode::JOIN_ROOM, *_roomToJoin);
    else
        sendMessage(OpCode::CREATE_ROOM);
}

void BlastClient::sendMessage(OpCode opcode)
{
    engine::net::Packet packet;

    packet.encodeAndPushData(opcode);
    _network.send(packet);
}

void BlastClient::sendMessage(OpCode opcode, uint8_t data)
{
    engine::net::Packet packet;

    packet.encodeAndPushData(opcode);
    packet.encodeAndPushData(data);
    _network.send(packet);
}

void BlastClient::handlePackets()
{
    for (engine::net::Packet &packet : _network.receiveAll()) {
        try {
            OpCode opcode = packet.decodeData<OpCode>();

            if (opcode == OpCode::ROOM_LIST && _connection == Connection::CONNECTING) {
                handleRoomList(packet);
            } else if (opcode == OpCode::CONNECT_ACCEPT && _connection == Connection::JOINING) {
                enterRoom(packet.decodeData<uint8_t>());
            } else if (opcode == OpCode::CONNECT_REJECT && _connection == Connection::JOINING) {
                backToLobby("That room is not free any more, looking for another one...");
            } else if (opcode == OpCode::SNAPSHOT && _connection == Connection::IN_ROOM) {
                if (_lastSnapshotSequence && !engine::net::isNewerSequence(packet.getSequence(), *_lastSnapshotSequence))
                    continue;
                _lastSnapshotSequence = packet.getSequence();
                _silence = 0.F;
                applySnapshot(blastPacket::readSnapshot(packet));
            }
        } catch (const std::exception &) {
        }
    }
}

void BlastClient::handleRoomList(engine::net::Packet &packet)
{
    std::vector<blastPacket::RoomInfo> rooms = blastPacket::readRoomList(packet);

    _roomToJoin.reset();
    for (const blastPacket::RoomInfo &room : rooms) {
        if (room.phase == Phase::WAITING && room.players < blastPacket::MAX_PLAYERS) {
            _roomToJoin = room.id;
            break;
        }
    }
    _status = _roomToJoin ? "Joining room " + std::to_string(*_roomToJoin + 1) + "..." : "Creating a room...";
    _connection = Connection::JOINING;
    _retryTimer = 0.F;
}

void BlastClient::enterRoom(uint8_t slot)
{
    clearWorld();
    _connection = Connection::IN_ROOM;
    _slot = slot;
    _ready = false;
    _silence = 0.F;
    _lastSnapshotSequence.reset();
    _snapshot.reset();
    _status.clear();
}

void BlastClient::backToLobby(const std::string &status)
{
    clearWorld();
    _connection = Connection::CONNECTING;
    _status = status;
    _retryTimer = 0.F;
    _slot = blastPacket::NO_SLOT;
    _snapshot.reset();
}

void BlastClient::applySnapshot(blastPacket::Snapshot snapshot)
{
    std::unordered_set<std::uint32_t> seen;

    mirrorTiles(snapshot);
    for (const EntityInfo &info : snapshot.entities) {
        mirror(info);
        seen.insert(info.id);
    }
    for (auto it = _mirrors.begin(); it != _mirrors.end();) {
        if (seen.count(it->first) != 0) {
            ++it;
            continue;
        }
        _world.kill_entity(registry::entity_from_index(it->second.entity));
        it = _mirrors.erase(it);
    }
    if (_snapshot) {
        playEvents(*_snapshot, snapshot);
        if (_snapshot->phase != Phase::WAITING && snapshot.phase == Phase::WAITING)
            _ready = false;
    }
    _snapshot = std::move(snapshot);
    _sinceSnapshot.restart();
}

void BlastClient::mirrorTiles(const blastPacket::Snapshot &snapshot)
{
    if (snapshot.width != _gridWidth || snapshot.height != _gridHeight) {
        for (std::size_t id : _tileEntities)
            _world.kill_entity(registry::entity_from_index(id));
        for (std::size_t id : _itemEntities)
            _world.kill_entity(registry::entity_from_index(id));
        _tileEntities.clear();
        _itemEntities.clear();
        _gridWidth = snapshot.width;
        _gridHeight = snapshot.height;
        _hasCamera = false;
        for (int row = 0; row < _gridHeight; ++row) {
            for (int col = 0; col < _gridWidth; ++col) {
                vec2 corner{static_cast<float>(col) * blastPacket::TILE_SIZE, static_cast<float>(row) * blastPacket::TILE_SIZE};
                float inset = (blastPacket::TILE_SIZE - ITEM_SIZE) / 2.F;
                entity_t base = _world.spawn_entity();
                entity_t item = _world.spawn_entity();

                _world.add_component(base, component::position{corner});
                _world.add_component(item, component::position{corner + vec2{inset, inset}});
                _tileEntities.push_back(base);
                _itemEntities.push_back(item);
            }
        }
    }
    for (std::size_t i = 0; i < _tileEntities.size() && i < snapshot.tiles.size(); ++i) {
        bool alternate = (i % _gridWidth + i / _gridWidth) % 2 == 0;

        _world.add_component(registry::entity_from_index(_tileEntities[i]), tileSprite(snapshot.tiles[i], alternate));
        _world.add_component(registry::entity_from_index(_itemEntities[i]), itemSprite(snapshot.tiles[i]));
    }
}

void BlastClient::mirror(const EntityInfo &info)
{
    vec2 position = positionOf(info);
    auto found = _mirrors.find(info.id);

    if (found != _mirrors.end() && found->second.type != info.type) {
        _world.kill_entity(registry::entity_from_index(found->second.entity));
        _mirrors.erase(found);
        found = _mirrors.end();
    }
    if (found == _mirrors.end()) {
        entity_t entity = _world.spawn_entity();

        _world.add_component(entity, component::position{position});
        _world.add_component(entity, component::previous_position{position, false});
        found = _mirrors.emplace(info.id, Mirror{entity, info.type}).first;
    } else {
        entity_t entity = registry::entity_from_index(found->second.entity);
        component::position &current = *_world.get_components<component::position>()[found->second.entity];

        _world.add_component(entity, component::previous_position{current.p, true});
        current.p = position;
    }
    _world.add_component(registry::entity_from_index(found->second.entity), spriteOf(info));
}

component::sprite BlastClient::spriteOf(const EntityInfo &info) const
{
    component::sprite look;
    bool blinkOn = static_cast<int>(_animationClock.getElapsedTime().asSeconds() / BLINK_PERIOD) % 2 == 0;

    if (info.type == EntityType::BOMB) {
        look.display_size = vec2{BOMB_SIZE, BOMB_SIZE};
        look.layer = 2;
        look.color = info.state == EntityState::BLINK && blinkOn ? rgb(230, 60, 40) : rgb(24, 24, 30);
        return look;
    }
    look.display_size = vec2{blastPacket::TILE_SIZE, blastPacket::TILE_SIZE};
    look.layer = 3;
    look.texture_id = _config.assets.id_of("p" + std::to_string(info.slot + 1)
        + (info.state == EntityState::WALK ? "_run" : "_idle"));
    if (_textures.count(look.texture_id) == 0) {
        sf::Color color = slotColor(info.slot);

        look.color = component::colors{.r = color.r, .g = color.g, .b = color.b, .a = color.a};
    }
    if (info.facing == Direction::LEFT)
        look.display_size.x = -look.display_size.x;
    return look;
}

void BlastClient::clearWorld()
{
    for (const auto &[id, mirrored] : _mirrors)
        _world.kill_entity(registry::entity_from_index(mirrored.entity));
    for (std::size_t id : _tileEntities)
        _world.kill_entity(registry::entity_from_index(id));
    for (std::size_t id : _itemEntities)
        _world.kill_entity(registry::entity_from_index(id));
    _mirrors.clear();
    _tileEntities.clear();
    _itemEntities.clear();
    _gridWidth = 0;
    _gridHeight = 0;
    _hasCamera = false;
}

}
