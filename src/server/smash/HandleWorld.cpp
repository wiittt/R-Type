/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** HandleWorld
*/

#include <iostream>
#include "game/game_systems.hpp"
#include "server/smash/SmashServer.hpp"
#include "components/components.hpp"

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
