/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** SendPackets
*/

#include "server/smash/SmashServer.hpp"
#include "components/components.hpp"
#include "engine/ecs/zipper_iterator.hpp"

// Sent packets

void SmashServer::send(int clientId, smashPacket::OpCode opcode)
{
    engine::net::Packet packet(clientId);

    packet.encodeAndPushData(opcode);
    _network.send(packet);
}

void SmashServer::send(int clientId, smashPacket::OpCode opcode, uint8_t data)
{
    engine::net::Packet packet(clientId);

    packet.encodeAndPushData(opcode);
    packet.encodeAndPushData(data);
    _network.send(packet);
}

void SmashServer::sendToAll(engine::net::Packet packet)
{
    for (const auto &entry : _players) {
        packet.setClientId(entry.first);
        _network.send(packet);
    }
}

// topLeft and size: the rectangle the client draws
static smashPacket::EntityInfo makeEntityInfo(std::size_t id, smashPacket::EntityType type, vec2 topLeft, vec2 size)
{
    smashPacket::EntityInfo info;

    info.id = static_cast<uint32_t>(id);
    info.type = type;
    info.x = topLeft.x;
    info.y = topLeft.y;
    info.width = static_cast<uint16_t>(size.x);
    info.height = static_cast<uint16_t>(size.y);
    return info;
}

// The action in progress if there is one, else how the character moves
static smashPacket::EntityState characterState(const component::state &status, const component::velocity &vel,
    const component::grounded &ground)
{
    switch (status.current) {
        case component::player_state::ATTACK:
            return smashPacket::EntityState::ATTACK;
        case component::player_state::SPECIAL_ATTACK:
            return smashPacket::EntityState::SPECIAL;
        case component::player_state::HIT:
            return smashPacket::EntityState::HIT;
        case component::player_state::SHIELD:
            return smashPacket::EntityState::SHIELD;
        case component::player_state::IDLE:
            break;
    }
    if (!ground.on_ground)
        return smashPacket::EntityState::JUMP;
    if (vel.v.x != 0.F)
        return smashPacket::EntityState::RUN;
    return smashPacket::EntityState::IDLE;
}

void SmashServer::sendSnapshot()
{
    const registry &world = _registry;
    const auto &positions = world.get_components<component::position>();
    const auto &velocities = world.get_components<component::velocity>();
    const auto &colliders = world.get_components<component::collider>();
    const auto &grounds = world.get_components<component::grounded>();
    const auto &states = world.get_components<component::state>();
    const auto &lives = world.get_components<component::lives>();
    const auto &damages = world.get_components<component::damage>();
    const auto &solids = world.get_components<component::solid>();
    const auto &oneWays = world.get_components<component::one_way>();
    const auto &hitBoxes = world.get_components<component::hit_box>();
    const auto &owners = world.get_components<component::owner>();
    const auto &scales = world.get_components<component::gravity_scale>();
    const auto &held = world.get_components<component::held_item>();
    const auto &items = world.get_components<component::item>();
    const auto &bombs = world.get_components<component::bomb>();
    smashPacket::Snapshot snapshot;

    snapshot.phase = _phase;
    snapshot.round = _round;
    snapshot.winner = _winner;
    snapshot.timeLeft = timeLeft();
    for (const auto &entry : _players) {
        const Player &player = entry.second;
        smashPacket::PlayerInfo info;

        info.slot = player.slot;
        info.lives = _rules.end == match_end::LIVES ? static_cast<uint8_t>(lives[player.entity]->count) : 0;
        info.damage = static_cast<uint16_t>(damages[player.entity]->percentage);
        info.skin = player.skin;
        info.heldItem = player.entity < held.size() && held[player.entity] ? held[player.entity]->kind
            : smashPacket::NO_ITEM;
        snapshot.players.push_back(info);

        if (isEliminated(player))
            continue; // still on the HUD, no longer in the arena
        const component::collider &body = *colliders[player.entity];
        smashPacket::EntityInfo character = makeEntityInfo(player.entity, smashPacket::EntityType::PLAYER,
            positions[player.entity]->p + body.offset, body.size);
        character.slot = player.slot;
        character.state = characterState(*states[player.entity], *velocities[player.entity], *grounds[player.entity]);
        character.facingLeft = player.facingLeft ? 1 : 0;
        snapshot.entities.push_back(character);
    }
    for (auto &&[id, pos, col, solid] : indexed_zipper(positions, colliders, solids))
        snapshot.entities.push_back(makeEntityInfo(id, smashPacket::EntityType::PLATFORM, pos.p + col.offset, col.size));
    for (auto &&[id, pos, col, oneWay] : indexed_zipper(positions, colliders, oneWays))
        snapshot.entities.push_back(makeEntityInfo(id, smashPacket::EntityType::PLATFORM, pos.p + col.offset, col.size));
    // a hitbox with a velocity is a projectile, melee hitboxes don't move by themselves
    for (auto &&[id, pos, box, vel, from] : indexed_zipper(positions, hitBoxes, velocities, owners)) {
        smashPacket::EntityInfo projectile = makeEntityInfo(id, smashPacket::EntityType::PROJECTILE,
            pos.p + box.offset, box.size);
        projectile.slot = slotOf(from.id);
        projectile.facingLeft = vel.v.x < 0.F ? 1 : 0;
        snapshot.entities.push_back(projectile);
    }
    for (auto &&[id, pos, box, scale] : indexed_zipper(positions, hitBoxes, scales))
        snapshot.entities.push_back(makeEntityInfo(id, smashPacket::EntityType::ROCK, pos.p + box.offset, box.size));
    // an item on the ground: its slot is the index of its definition in config/items.json
    for (auto &&[id, pos, col, thing] : indexed_zipper(positions, colliders, items)) {
        smashPacket::EntityInfo item = makeEntityInfo(id, smashPacket::EntityType::ITEM, pos.p + col.offset, col.size);

        item.slot = thing.kind;
        snapshot.entities.push_back(item);
    }
    // a thrown bomb: its slot is the player who threw it
    for (auto &&[id, pos, col, thing] : indexed_zipper(positions, colliders, bombs)) {
        smashPacket::EntityInfo bomb = makeEntityInfo(id, smashPacket::EntityType::BOMB, pos.p + col.offset, col.size);

        bomb.slot = slotOf(thing.owner);
        snapshot.entities.push_back(bomb);
    }

    engine::net::Packet packet;
    packet.encodeAndPushData(smashPacket::OpCode::SNAPSHOT);
    smashPacket::writeSnapshot(packet, snapshot);
    sendToAll(packet);
}
