/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** ScreenShake
*/

#include "client/ScreenShake.hpp"
#include <algorithm>
#include <cmath>
#include "client/World.hpp"

static const EntityInfo *findCharacter(const Snapshot &snapshot, uint8_t slot)
{
    for (const EntityInfo &entity : snapshot.entities) {
        if (entity.type == EntityType::PLAYER && entity.slot == slot)
            return &entity;
    }
    return nullptr;
}

static const PlayerInfo *findPlayer(const Snapshot &snapshot, uint8_t slot)
{
    for (const PlayerInfo &player : snapshot.players) {
        if (player.slot == slot)
            return &player;
    }
    return nullptr;
}

// the strongest shake between two snapshots, 0 if nothing happened
static float shakeAmount(const Snapshot &before, const Snapshot &after)
{
    float amount = 0.f;

    for (const EntityInfo &entity : after.entities) {
        if (entity.type != EntityType::PLAYER)
            continue;
        const EntityInfo *old = findCharacter(before, entity.slot);
        if (old == nullptr)
            continue;
        if (entity.state == EntityState::HIT && old->state != EntityState::HIT)
            amount = std::max(amount, SHAKE_HIT);
        // a respawn teleports the character, the only way to see a KO in timer mode
        if (std::hypot(entity.x - old->x, entity.y - old->y) > TELEPORT_DISTANCE)
            amount = std::max(amount, SHAKE_KO);
    }
    for (const PlayerInfo &player : after.players) {
        const PlayerInfo *old = findPlayer(before, player.slot);
        if (old == nullptr)
            continue;
        if (player.damage >= old->damage + BIG_HIT_DAMAGE)
            amount = std::max(amount, SHAKE_BIG_HIT);
        if (player.lives < old->lives)
            amount = std::max(amount, SHAKE_KO);
    }
    return amount;
}

void ScreenShake::onSnapshot(const Snapshot &before, const Snapshot &after)
{
    // the countdown puts everybody back on their spawn, it is not a KO
    if (before.phase != MatchPhase::FIGHTING || after.phase != MatchPhase::FIGHTING)
        return;
    float amount = shakeAmount(before, after);
    if (amount > 0.f)
        engine::add_shake(_state, amount);
}

void ScreenShake::update(float frameTime)
{
    engine::update_shake(_state, _config, frameTime);
}

engine::camera ScreenShake::apply(const engine::camera &camera) const
{
    engine::camera shaken = camera;

    shaken.center = camera.center + engine::shake_offset(_state, _config, camera);
    return shaken;
}