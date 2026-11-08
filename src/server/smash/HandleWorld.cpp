/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** HandleWorld
*/

#include "game/game_systems.hpp"
#include "server/smash/SmashServer.hpp"
#include "components/components.hpp"

// World (ECS)

// The stage of the arena is solid, its platforms are one-way
void SmashServer::spawnStage()
{
    entity_t stage = _registry.spawn_entity();

    _registry.add_component(stage, component::position{_arena.stage.pos});
    _registry.add_component(stage, component::collider{_arena.stage.size, vec2{}});
    _registry.add_component(stage, component::solid{});
    for (const arena_rect &rect : _arena.platforms) {
        entity_t platform = _registry.spawn_entity();

        _registry.add_component(platform, component::position{rect.pos});
        _registry.add_component(platform, component::collider{rect.size, vec2{}});
        _registry.add_component(platform, component::one_way{});
    }

    entity_t arena = _registry.spawn_entity();

    _registry.add_component(arena, component::arena_bounds{ARENA_MIN, ARENA_MAX});
}

// The player's character, with everything the physics systems need to move it
std::size_t SmashServer::spawnCharacter(uint8_t slot)
{
    entity_t character = _registry.spawn_entity();

    _registry.add_component(character, component::position{spawnPoint(slot)});
    _registry.add_component(character, component::velocity{});
    _registry.add_component(character, component::collider{PLAYER_SIZE, vec2{}});
    _registry.add_component(character, component::grounded{});
    _registry.add_component(character, component::drop_through{});
    _registry.add_component(character, component::gravity_scale{});
    _registry.add_component(character, component::input_actions{});
    _registry.add_component(character, component::move_stats{});
    _registry.add_component(character, component::state{});
    _registry.add_component(character, component::lives{startLives()});
    _registry.add_component(character, component::spawn_point{spawnPoint(slot)});
    _registry.add_component(character, component::damage{});
    return character;
}

// The stage is split in MAX_PLAYERS columns, one per slot
vec2 SmashServer::spawnPoint(uint8_t slot) const
{
    float column = _arena.stage.size.x / MAX_PLAYERS;

    return {_arena.stage.pos.x + (static_cast<float>(slot) + 0.5F) * column - PLAYER_SIZE.x / 2.F, SPAWN_Y};
}

// Gives the buttons of the last PLAYER_INPUT to input_system
void SmashServer::applyInputs()
{
    auto &inputs = _registry.get_components<component::input_actions>();
    auto &states = _registry.get_components<component::state>();

    for (auto &entry : _players) {
        Player &player = entry.second;
        component::input_actions &input = *inputs[player.entity];
        uint8_t buttons = canPlay(player) ? player.buttons : 0; // frozen in COUNTDOWN, MATCH_OVER or when out

        input.left = (buttons & smashPacket::Button::LEFT) != 0;
        input.right = (buttons & smashPacket::Button::RIGHT) != 0;
        input.down = (buttons & smashPacket::Button::DOWN) != 0;
        input.jump = (buttons & smashPacket::Button::JUMP) != 0;
        input.attack = (buttons & smashPacket::Button::ATTACK) != 0;
        input.special = (buttons & smashPacket::Button::SPECIAL) != 0;
        input.shield = (buttons & smashPacket::Button::SHIELD) != 0;
        updateShield(player, input.shield); // before the attacks: a shield blocks them
        bool idle = states[player.entity]->current == component::player_state::IDLE;

        if (player.charge && (!idle || !canPlay(player)))
            player.charge.reset();
        if (input.left != input.right && idle && !player.charge)
            player.facingLeft = input.left; // no turning during attack, hit or shield
        if (input.attack && !player.attackHeld && idle) {
            // holding a bomb: ATTACK throws it instead of hitting
            if (!throw_held_item(_registry, player.entity, player.facingLeft, _items.config()))
                player.charge = 0.F;
        }
        else if (player.charge && !input.attack)
            releaseCharge(player);
        else if (input.special && !player.specialHeld && idle && !player.charge)
            startSpecial(player);
        player.attackHeld = input.attack;
        player.specialHeld = input.special;
        if (player.charge) {
            input.left = false;
            input.right = false;
            input.jump = false;
        }
    }
}

void SmashServer::rememberLives()
{
    auto &lives = _registry.get_components<component::lives>();

    for (auto &entry : _players)
        entry.second.livesBeforeStep = lives[entry.second.entity]->count;
}

void SmashServer::applyKnockOuts()
{
    auto &lives = _registry.get_components<component::lives>();

    for (auto &entry : _players) {
        Player &player = entry.second;

        if (lives[player.entity]->count < player.livesBeforeStep)
            onKnockOut(player);
    }
}

// Back on its spawn point, as at the start of the match (lives and score are not touched)
void SmashServer::placeAtSpawn(Player &player)
{
    entity_t character = registry::entity_from_index(player.entity);

    endAttack(player);
    player.stateTimer = 0.F;
    player.lastHitBy = smashPacket::NO_SLOT;
    _registry.add_component(character,
        component::position{_registry.get_components<component::spawn_point>()[player.entity]->p});
    _registry.add_component(character, component::velocity{});
    _registry.add_component(character, component::collider{PLAYER_SIZE, vec2{}}); // back if it was removed
    _registry.get_components<component::damage>()[player.entity]->percentage = 0.F;
    _registry.get_components<component::state>()[player.entity]->current = component::player_state::IDLE;
}

// Out of lives: no body and no velocity, so the physics, the hits and the snapshot skip its character
void SmashServer::removeFromArena(Player &player)
{
    entity_t character = registry::entity_from_index(player.entity);

    endAttack(player);
    player.stateTimer = 0.F;
    _registry.get_components<component::state>()[player.entity]->current = component::player_state::IDLE;
    _registry.remove_component<component::velocity>(character);
    _registry.remove_component<component::collider>(character);
}
