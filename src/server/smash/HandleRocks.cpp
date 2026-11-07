/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** HandleRocks
*/

#include <random>
#include <vector>
#include "server/smash/SmashServer.hpp"
#include "components/components.hpp"
#include "engine/ecs/zipper_iterator.hpp"

// Arena event: rocks fall on the stage during a fight.
// A rock is a hit_box that falls (velocity + gravity_scale) and has no owner: projectiles have an owner
// and no gravity, characters have no hit_box.

// One rock every ROCK_INTERVAL while FIGHTING. A rock hits the players it touches, then breaks on anything.
void SmashServer::updateRocks(float dt)
{
    if (_phase == smashPacket::MatchPhase::FIGHTING) {
        _rockTimer -= dt;
        if (_rockTimer <= 0.F) {
            spawnRock();
            _rockTimer += ROCK_INTERVAL;
        }
    }
    auto &positions = _registry.get_components<component::position>();
    auto &hitBoxes = _registry.get_components<component::hit_box>();
    auto &velocities = _registry.get_components<component::velocity>();
    auto &scales = _registry.get_components<component::gravity_scale>();
    auto &touches = _registry.get_components<component::touches>();
    std::vector<std::size_t> rocks;

    for (auto &&[id, box, vel, scale] : indexed_zipper(hitBoxes, velocities, scales))
        rocks.push_back(id);
    for (std::size_t id : rocks) {
        std::vector<std::size_t> victims = touches[id]->victims; // copy: a hit can kill entities
        component::hit_box box = *hitBoxes[id];
        float rockCenter = positions[id]->p.x + box.offset.x + box.size.x / 2.F;

        if (victims.empty())
            continue;
        for (std::size_t victimEntity : victims) {
            for (auto &entry : _players) {
                Player &player = entry.second;
                float playerCenter = positions[player.entity]->p.x + PLAYER_SIZE.x / 2.F;

                if (player.entity == victimEntity)
                    hitPlayer(player, box, playerCenter < rockCenter, smashPacket::NO_SLOT); // pushed away from it
            }
        }
        _registry.kill_entity(registry::entity_from_index(id));
    }
}

// Above the screen, anywhere over the stage
void SmashServer::spawnRock()
{
    std::uniform_real_distribution<float> spot(STAGE_POS.x, STAGE_POS.x + STAGE_SIZE.x - ROCK_SIZE.x);
    entity_t rock = _registry.spawn_entity();

    _registry.add_component(rock, component::position{vec2{spot(_random), -ROCK_SIZE.y}});
    _registry.add_component(rock, component::velocity{});
    _registry.add_component(rock, component::gravity_scale{ROCK_GRAVITY_SCALE});
    _registry.add_component(rock, component::hit_box{ROCK_SIZE, vec2{}, ROCK_DAMAGE, ROCK_KNOCKBACK,
        ROCK_KNOCKBACK_SCALE});
    _registry.add_component(rock, component::touches{});
    _registry.add_component(rock, component::lifetime{ROCK_LIFETIME});
}

// The fight is over: the rocks still falling must not hit anyone
void SmashServer::removeRocks()
{
    auto &hitBoxes = _registry.get_components<component::hit_box>();
    auto &velocities = _registry.get_components<component::velocity>();
    auto &scales = _registry.get_components<component::gravity_scale>();
    std::vector<std::size_t> rocks;

    for (auto &&[id, box, vel, scale] : indexed_zipper(hitBoxes, velocities, scales))
        rocks.push_back(id);
    for (std::size_t id : rocks)
        _registry.kill_entity(registry::entity_from_index(id));
}
