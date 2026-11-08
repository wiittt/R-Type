/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** SnapshotSounds
*/


#include "client/SnapshotSounds.hpp"

using smashPacket::EntityState;

// the character of a slot in a snapshot, nullptr if he is not in it
static const EntityInfo *findCharacter(const Snapshot &snapshot, uint8_t slot)
{
    for (const EntityInfo &entity : snapshot.entities) {
        if (entity.type == EntityType::PLAYER && entity.slot == slot)
            return &entity;
    }
    return nullptr;
}

void playSnapshotSounds(Audio &audio, const Snapshot &before, const Snapshot &after)
{
    // a character who starts an action
    for (const EntityInfo &entity : after.entities) {
        if (entity.type != EntityType::PLAYER)
            continue;
        const EntityInfo *old = findCharacter(before, entity.slot);
        if (old == nullptr || old->state == entity.state)
            continue;
        if (entity.state == EntityState::JUMP)
            audio.play(SoundEffect::JUMP);
        else if (entity.state == EntityState::ATTACK || entity.state == EntityState::SPECIAL)
            audio.play(SoundEffect::ATTACK);
        else if (entity.state == EntityState::HIT)
            audio.play(SoundEffect::HIT);
    }
    // a player who lost a life
    for (const PlayerInfo &player : after.players) {
        for (const PlayerInfo &old : before.players) {
            if (old.slot == player.slot && player.lives < old.lives)
                audio.play(SoundEffect::KO);
        }
    }
}
