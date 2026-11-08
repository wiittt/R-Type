/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** HandleAttack
*/

#include <algorithm>
#include "server/smash/SmashServer.hpp"
#include "components/components.hpp"

// Combat: basic attack and what happens when a character is hit

// Basic attack: a hitbox in front of the character for ATTACK_DURATION
void SmashServer::startAttack(Player &player, bool charged)
{
    entity_t hitbox = _registry.spawn_entity();
    vec2 offset{player.facingLeft ? -ATTACK_SIZE.x : PLAYER_SIZE.x, ATTACK_Y};
    float damage = charged ? ATTACK_DAMAGE * CHARGED_DAMAGE_SCALE : ATTACK_DAMAGE;

    _registry.add_component(hitbox, component::position{_registry.get_components<component::position>()[player.entity]->p});
    _registry.add_component(hitbox,
        component::hit_box{ATTACK_SIZE, offset, damage, ATTACK_KNOCKBACK, ATTACK_KNOCKBACK_SCALE});
    _registry.add_component(hitbox, component::owner{player.entity});
    _registry.add_component(hitbox, component::touches{});
    _registry.get_components<component::state>()[player.entity]->current =
        charged ? component::player_state::SPECIAL_ATTACK : component::player_state::ATTACK;
    player.attack = hitbox;
    player.attackHits.clear();
    player.stateTimer = charged ? CHARGED_ATTACK_DURATION : ATTACK_DURATION;
}

void SmashServer::releaseCharge(Player &player)
{
    bool charged = player.charge && *player.charge >= CHARGE_TIME;

    player.charge.reset();
    startAttack(player, charged);
}

void SmashServer::endAttack(Player &player)
{
    player.charge.reset();
    if (!player.attack)
        return;
    _registry.kill_entity(registry::entity_from_index(*player.attack));
    player.attack.reset();
}

// After the systems: attacks hit what hit_report_system found, then ATTACK, SPECIAL_ATTACK and HIT run out.
// SHIELD has no timer: it lasts while the button is held (updateShield).
// dt is registry::dt(): 0 during a hitstop, so the timers wait too.
void SmashServer::updateCombat(float dt)
{
    auto &states = _registry.get_components<component::state>();

    updateProjectiles();
    for (auto &entry : _players) {
        Player &player = entry.second;
        component::state &status = *states[player.entity];

        if (player.attack)
            applyHits(player);
        if (player.charge && status.current == component::player_state::IDLE) {
            *player.charge += dt;
            if (*player.charge >= CHARGE_MAX)
                releaseCharge(player);
            continue;
        }
        if (status.current == component::player_state::IDLE || status.current == component::player_state::SHIELD)
            continue;
        player.stateTimer -= dt;
        if (player.stateTimer <= 0.F) {
            endAttack(player);
            status.current = component::player_state::IDLE;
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
            hitPlayer(victim, box, attacker.facingLeft, attacker.slot);
        }
    }
    positions[*attacker.attack]->p = positions[attacker.entity]->p; // the hitbox follows the character
}

// The more damage the victim has, the further it flies. attackerSlot gets the KO if the victim falls.
// A shield blocks the whole hit: no damage, no knockback, no hitstun, no KO credit.
void SmashServer::hitPlayer(Player &victim, const component::hit_box &box, bool towardLeft, uint8_t attackerSlot,
    bool hitstop)
{
    if (isEliminated(victim) || isShielding(victim))
        return;
    component::damage &damage = *_registry.get_components<component::damage>()[victim.entity];
    vec2 direction{towardLeft ? -KNOCKBACK_DIR.x : KNOCKBACK_DIR.x, KNOCKBACK_DIR.y};

    victim.lastHitBy = attackerSlot;
    damage.percentage += box.base_damage;
    _registry.get_components<component::velocity>()[victim.entity]->v =
        direction * (box.base_knockback + box.knockback_scale * damage.percentage);
    endAttack(victim); // a hit cancels the victim's own attack
    _registry.get_components<component::state>()[victim.entity]->current = component::player_state::HIT;
    victim.stateTimer = HITSTUN;
    if (hitstop)
        _registry.freeze(std::min(HITSTOP_BASE + HITSTOP_PER_DAMAGE * box.base_damage, HITSTOP_MAX));
}
