/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** HandleSpecialAttack
*/

#include <vector>
#include "server/smash/SmashServer.hpp"
#include "components/components.hpp"
#include "engine/ecs/zipper_iterator.hpp"

// Combat: special attack (projectiles)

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

// Anything with a body stops a projectile, except one-way platforms: it hits the characters it touches,
// then it is gone
void SmashServer::updateProjectiles()
{
    auto &hitBoxes = _registry.get_components<component::hit_box>();
    auto &velocities = _registry.get_components<component::velocity>();
    auto &touches = _registry.get_components<component::touches>();
    auto &owners = _registry.get_components<component::owner>();
    auto &oneWays = _registry.get_components<component::one_way>();
    std::vector<std::size_t> projectiles;

    for (auto &&[id, box, vel, from] : indexed_zipper(hitBoxes, velocities, owners))
        projectiles.push_back(id);
    for (std::size_t id : projectiles) {
        std::vector<std::size_t> victims;

        for (std::size_t touched : touches[id]->victims) {
            if (touched >= oneWays.size() || !oneWays[touched])
                victims.push_back(touched);
        }
        if (victims.empty())
            continue;
        uint8_t shooter = id < owners.size() && owners[id] ? slotOf(owners[id]->id) : smashPacket::NO_SLOT;

        for (std::size_t victimEntity : victims) {
            for (auto &entry : _players) {
                if (entry.second.entity == victimEntity)
                    hitPlayer(entry.second, *hitBoxes[id], velocities[id]->v.x < 0.F, shooter);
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
