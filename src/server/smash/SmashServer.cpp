/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** SmashServer
*/

#include "server/smash/SmashServer.hpp"
#include <algorithm>
#include <deque>
#include <iostream>
#include <vector>
#include "components/components.hpp"
#include "engine/ecs/systems.hpp"
#include "engine/ecs/timer.hpp"
#include "engine/ecs/zipper_iterator.hpp"

SmashServer::SmashServer(PacketsQueue<smashPacket::Packet> &packetsQueue, NetworkServer &network)
    : _packetsQueue(packetsQueue), _network(network)
{
    register_components(_registry);
    register_physics_systems(_registry);
    spawnStage();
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
            applyInputs();
            for (int step = 0; step < steps; ++step) {
                _registry.run_systems(static_cast<float>(timer.dt()));
                updateCombat(static_cast<float>(timer.dt()));
            }
            respawnFallenPlayers();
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
    player.entity = spawnCharacter(player.slot);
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
    switch (status.state) {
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
    if (!ground.grounded)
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
    const auto &hitBoxes = world.get_components<component::hit_box>();
    const auto &owners = world.get_components<component::owner>();
    smashPacket::Snapshot snapshot;

    snapshot.phase = _phase;
    for (const auto &entry : _players) {
        const Player &player = entry.second;
        smashPacket::PlayerInfo info;

        info.slot = player.slot;
        info.lives = static_cast<uint8_t>(lives[player.entity]->lives);
        info.damage = static_cast<uint16_t>(damages[player.entity]->percentage);
        snapshot.players.push_back(info);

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
    // a hitbox with a velocity is a projectile, melee hitboxes don't move by themselves
    for (auto &&[id, pos, box, vel, from] : indexed_zipper(positions, hitBoxes, velocities, owners)) {
        smashPacket::EntityInfo projectile = makeEntityInfo(id, smashPacket::EntityType::PROJECTILE,
            pos.p + box.offset, box.size);
        projectile.slot = slotOf(from.id);
        projectile.facingLeft = vel.v.x < 0.F ? 1 : 0;
        snapshot.entities.push_back(projectile);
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

// World (ECS)

void SmashServer::spawnStage()
{
    entity_t stage = _registry.spawn_entity();

    _registry.add_component(stage, component::position{STAGE_POS});
    _registry.add_component(stage, component::collider{STAGE_SIZE, vec2{}});
    _registry.add_component(stage, component::solid{});
}

// The player's character, with everything the physics systems need to move it
std::size_t SmashServer::spawnCharacter(uint8_t slot)
{
    entity_t character = _registry.spawn_entity();

    _registry.add_component(character, component::position{spawnPoint(slot)});
    _registry.add_component(character, component::velocity{});
    _registry.add_component(character, component::collider{PLAYER_SIZE, vec2{}});
    _registry.add_component(character, component::grounded{});
    _registry.add_component(character, component::gravity_scale{});
    _registry.add_component(character, component::input_actions{});
    _registry.add_component(character, component::move_stats{});
    _registry.add_component(character, component::state{});
    _registry.add_component(character, component::lives{});
    _registry.add_component(character, component::damage{});
    return character;
}

// The stage is split in MAX_PLAYERS columns, one per slot
vec2 SmashServer::spawnPoint(uint8_t slot)
{
    float column = STAGE_SIZE.x / MAX_PLAYERS;

    return {STAGE_POS.x + (static_cast<float>(slot) + 0.5F) * column - PLAYER_SIZE.x / 2.F, SPAWN_Y};
}

// Gives the buttons of the last PLAYER_INPUT to input_system
void SmashServer::applyInputs()
{
    auto &inputs = _registry.get_components<component::input_actions>();
    auto &states = _registry.get_components<component::state>();

    for (auto &entry : _players) {
        Player &player = entry.second;
        component::input_actions &input = *inputs[player.entity];
        bool idle = states[player.entity]->state == component::player_state::IDLE;

        input.left = (player.buttons & smashPacket::Button::LEFT) != 0;
        input.right = (player.buttons & smashPacket::Button::RIGHT) != 0;
        input.jump = (player.buttons & smashPacket::Button::JUMP) != 0;
        input.attack = (player.buttons & smashPacket::Button::ATTACK) != 0;
        input.special = (player.buttons & smashPacket::Button::SPECIAL) != 0;
        input.shield = (player.buttons & smashPacket::Button::SHIELD) != 0;
        if (input.left != input.right && idle)
            player.facingLeft = input.left; // no turning during attack or hit
        if (input.attack && !player.attackHeld && idle)
            startAttack(player);
        else if (input.special && !player.specialHeld && idle)
            startSpecial(player);
        player.attackHeld = input.attack;
        player.specialHeld = input.special;
    }
}

// No KO yet: a player who falls off the stage is put back on it
void SmashServer::respawnFallenPlayers()
{
    auto &positions = _registry.get_components<component::position>();
    auto &velocities = _registry.get_components<component::velocity>();
    auto &damages = _registry.get_components<component::damage>();
    auto &lives = _registry.get_components<component::lives>();

    for (const auto &entry : _players) {
        const Player &player = entry.second;
        component::position &pos = *positions[player.entity];

        if (pos.p.y > FALL_LIMIT) {
            pos.p = spawnPoint(player.slot);
            velocities[player.entity]->v = vec2{};
            damages[player.entity]->percentage = 0.F;
            lives[player.entity]->lives -= 1;
            if (lives[player.entity]->lives <= 0) {
                std::cout << "Player " << static_cast<int>(player.slot) + 1 << " is out of lives\n";
                // Implement KO with a "PLAYER_KO" packet and removePlayer() when the player is out of lives
            }
        }
    }
}

// Combat

// Basic attack: a hitbox in front of the character for ATTACK_DURATION
void SmashServer::startAttack(Player &player)
{
    entity_t hitbox = _registry.spawn_entity();
    vec2 offset{player.facingLeft ? -ATTACK_SIZE.x : PLAYER_SIZE.x, ATTACK_Y};

    _registry.add_component(hitbox, component::position{_registry.get_components<component::position>()[player.entity]->p});
    _registry.add_component(hitbox,
        component::hit_box{ATTACK_SIZE, offset, ATTACK_DAMAGE, ATTACK_KNOCKBACK, ATTACK_KNOCKBACK_SCALE});
    _registry.add_component(hitbox, component::owner{player.entity});
    _registry.add_component(hitbox, component::touches{});
    _registry.get_components<component::state>()[player.entity]->state = component::player_state::ATTACK;
    player.attack = hitbox;
    player.attackHits.clear();
    player.stateTimer = ATTACK_DURATION;
}

void SmashServer::endAttack(Player &player)
{
    if (!player.attack)
        return;
    _registry.kill_entity(registry::entity_from_index(*player.attack));
    player.attack.reset();
}

// After the systems: attacks hit what hit_report_system found, then ATTACK, SPECIAL_ATTACK and HIT run out
void SmashServer::updateCombat(float dt)
{
    auto &states = _registry.get_components<component::state>();

    updateProjectiles();
    for (auto &entry : _players) {
        Player &player = entry.second;
        component::state &status = *states[player.entity];

        if (player.attack)
            applyHits(player);
        if (status.state == component::player_state::IDLE)
            continue;
        player.stateTimer -= dt;
        if (player.stateTimer <= 0.F) {
            endAttack(player);
            status.state = component::player_state::IDLE;
        }
    }
}

// touches has no memory: attackHits keeps an attack from hitting the same character every tick
void SmashServer::applyHits(Player &attacker)
{
    auto &positions = _registry.get_components<component::position>();
    const component::hit_box &box = *_registry.get_components<component::hit_box>()[*attacker.attack];
    const component::touches &touches = *_registry.get_components<component::touches>()[*attacker.attack];

    for (std::size_t victimEntity : touches.victims) {
        for (auto &entry : _players) {
            Player &victim = entry.second;
            bool alreadyHit = std::find(attacker.attackHits.begin(), attacker.attackHits.end(), victimEntity)
                != attacker.attackHits.end();

            if (victim.entity != victimEntity || alreadyHit)
                continue;
            attacker.attackHits.push_back(victimEntity);
            hitPlayer(victim, box, attacker.facingLeft);
        }
    }
    positions[*attacker.attack]->p = positions[attacker.entity]->p; // the hitbox follows the character
}

// The more damage the victim has, the further it flies
void SmashServer::hitPlayer(Player &victim, const component::hit_box &box, bool towardLeft)
{
    component::damage &damage = *_registry.get_components<component::damage>()[victim.entity];
    vec2 direction{towardLeft ? -KNOCKBACK_DIR.x : KNOCKBACK_DIR.x, KNOCKBACK_DIR.y};

    damage.percentage += box.base_damage;
    _registry.get_components<component::velocity>()[victim.entity]->v =
        direction * (box.base_knockback + box.knockback_scale * damage.percentage);
    endAttack(victim); // a hit cancels the victim's own attack
    _registry.get_components<component::state>()[victim.entity]->state = component::player_state::HIT;
    victim.stateTimer = HITSTUN;
}

// Special attack: a projectile that flies straight ahead until it touches something (or its lifetime runs out)
void SmashServer::startSpecial(Player &player)
{
    vec2 shooter = _registry.get_components<component::position>()[player.entity]->p;
    vec2 offset{player.facingLeft ? -PROJECTILE_SIZE.x : PLAYER_SIZE.x, PROJECTILE_Y};
    vec2 speed{player.facingLeft ? -PROJECTILE_SPEED : PROJECTILE_SPEED, 0.F};
    entity_t projectile = _registry.spawn_entity();

    _registry.add_component(projectile, component::position{shooter + offset});
    _registry.add_component(projectile, component::velocity{speed});
    _registry.add_component(projectile, component::hit_box{PROJECTILE_SIZE, vec2{}, PROJECTILE_DAMAGE,
        PROJECTILE_KNOCKBACK, PROJECTILE_KNOCKBACK_SCALE});
    _registry.add_component(projectile, component::owner{player.entity});
    _registry.add_component(projectile, component::touches{});
    _registry.add_component(projectile, component::lifetime{PROJECTILE_LIFETIME});
    _registry.get_components<component::state>()[player.entity]->state = component::player_state::SPECIAL_ATTACK;
    player.stateTimer = SPECIAL_DURATION;
}

// Anything with a body stops a projectile: it hits the characters it touches, then it is gone
void SmashServer::updateProjectiles()
{
    auto &hitBoxes = _registry.get_components<component::hit_box>();
    auto &velocities = _registry.get_components<component::velocity>();
    auto &touches = _registry.get_components<component::touches>();
    std::vector<std::size_t> projectiles;

    for (auto &&[id, box, vel] : indexed_zipper(hitBoxes, velocities))
        projectiles.push_back(id);
    for (std::size_t id : projectiles) {
        const std::vector<std::size_t> &victims = touches[id]->victims;

        if (victims.empty())
            continue;
        for (std::size_t victimEntity : victims) {
            for (auto &entry : _players) {
                if (entry.second.entity == victimEntity)
                    hitPlayer(entry.second, *hitBoxes[id], velocities[id]->v.x < 0.F);
            }
        }
        _registry.kill_entity(registry::entity_from_index(id));
    }
}

// Its entity id will be reused: the projectiles of a player who left must not outlive it
void SmashServer::removeProjectiles(std::size_t ownerEntity)
{
    auto &hitBoxes = _registry.get_components<component::hit_box>();
    auto &velocities = _registry.get_components<component::velocity>();
    auto &owners = _registry.get_components<component::owner>();
    std::vector<std::size_t> owned;

    for (auto &&[id, box, vel, from] : indexed_zipper(hitBoxes, velocities, owners)) {
        if (from.id == ownerEntity)
            owned.push_back(id);
    }
    for (std::size_t id : owned)
        _registry.kill_entity(registry::entity_from_index(id));
}
