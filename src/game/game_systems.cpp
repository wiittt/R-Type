/*
** EPITECH PROJECT, 2026
** game_systems
** File description:
** Smash rules on top of the engine: input system and registration
*/

#include <cmath>
#include <optional>
#include "engine/ecs/zipper_iterator.hpp"
#include "engine/physics/aabb.hpp"
#include "game/game_systems.hpp"
#include "game/item_systems.hpp"

namespace {
    //? Rapproche 'value' de 'target' d'au plus 'max_delta' (sans dépasser la cible).
    auto approach(float value, float target, float max_delta) -> float
    {
        if (std::abs(target - value) <= max_delta) {
            return target;
        }
        return value + std::copysign(max_delta, target - value);
    }

    //? Valeur de base, multipliée tant que le boost dure.
    auto boosted(float base, float mult, float left) -> float
    {
        return left > 0.F ? base * mult : base;
    }

    //? Bouclier ou attaque en cours : le joueur reste sur place, sinon il glisse pendant l'attaque.
    //? En l'air, SPECIAL_ATTACK (le tir) garde le contrôle : pas d'arrêt net en plein saut.
    auto is_rooted(component::player_state state, bool on_ground) -> bool
    {
        if (state == component::player_state::SPECIAL_ATTACK) {
            return on_ground;
        }
        return state == component::player_state::SHIELD || state == component::player_state::ATTACK;
    }
}

void input_system(registry &reg,
    sparse_array<component::input_actions> const &inputs,
    sparse_array<component::move_stats> const &stats,
    sparse_array<component::state> const &states,
    sparse_array<component::grounded> const &grounds,
    sparse_array<component::velocity> &velocities,
    sparse_array<component::boost> const &boosts)
{
    auto const &out = reg.get_components<component::eliminated>();

    for (auto &&[idx, input, speeds, status, ground, vel] : indexed_zipper(inputs, stats, states, grounds, velocities)) {
        if (idx < out.size() && out[idx]) {
            continue;
        }
        if (status.current == component::player_state::HIT) {
            vel.v.x = approach(vel.v.x, 0.F, speeds.drag * reg.dt());
            continue;
        }
        //? Bouclier ou attaque : ne bouge pas (ni course ni saut)
        if (is_rooted(status.current, ground.on_ground)) {
            vel.v.x = 0.F;
            continue;
        }
        auto const direction = static_cast<float>(input.right) - static_cast<float>(input.left);
        float run_speed = speeds.run_speed;
        float jump_speed = speeds.jump_speed;
        if (idx < boosts.size() && boosts[idx]) {
            run_speed = boosted(run_speed, boosts[idx]->speed_mult, boosts[idx]->speed_left);
            jump_speed = boosted(jump_speed, boosts[idx]->jump_mult, boosts[idx]->jump_left);
        }
        bool const launched = std::abs(vel.v.x) > run_speed;
        bool const gliding = !ground.on_ground && direction == 0.F;
        auto const rate = (launched || gliding) ? speeds.drag : speeds.accel;

        vel.v.x = approach(vel.v.x, direction * run_speed, rate * reg.dt());
        if (input.jump && ground.on_ground) {
            vel.v.y = -jump_speed;
        }
    }
}

void drop_input_system(registry & /*reg*/,
    sparse_array<component::input_actions> const &inputs,
    sparse_array<component::state> const &states,
    sparse_array<component::grounded> const &grounds,
    sparse_array<component::drop_through> &drops)
{
    for (auto &&[input, status, ground, drop] : zipper(inputs, states, grounds, drops)) {
        bool const busy = status.current == component::player_state::HIT
            || is_rooted(status.current, ground.on_ground);

        if (busy || !input.down || !ground.on_ground) {
            continue;
        }
        drop.time_left = component::DEFAULT_DROP_TIME;
    }
}

void ko_system(registry &reg,
    sparse_array<component::position> &positions,
    sparse_array<component::velocity> &velocities,
    sparse_array<component::collider> const &colliders,
    sparse_array<component::lives> &lives,
    sparse_array<component::spawn_point> const &spawns,
    sparse_array<component::arena_bounds> const &arenas,
    sparse_array<component::damage> &damages,
    sparse_array<component::state> &states,
    sparse_array<component::previous_position> &previous_positions)
{
    std::optional<component::arena_bounds> arena;

    for (auto &&[bounds] : zipper(arenas)) {
        arena = bounds;
        break;
    }
    if (!arena) {
        return;
    }
    for (auto &&[idx, pos, vel, col, life, spawn] : indexed_zipper(positions, velocities, colliders, lives, spawns)) {
        if (life.count <= 0) {
            continue;
        }
        auto const body = make_aabb(aabb_config{.pos=pos.p, .offset=col.offset, .size=col.size});
        auto const center_x = (body.left + body.right) / 2.F;
        auto const center_y = (body.top + body.bottom) / 2.F;

        if (center_x >= arena->min.x && center_x <= arena->max.x
            && center_y >= arena->min.y && center_y <= arena->max.y) {
            continue;
        }
        --life.count;
        vel.v = vec2{};
        if (life.count <= 0) {
            reg.add_component_later(registry::entity_from_index(idx), component::eliminated{});
            continue;
        }
        pos.p = spawn.p;
        if (idx < damages.size() && damages[idx]) {
            damages[idx]->percentage = 0.F;
        }
        if (idx < states.size() && states[idx]) {
            states[idx]->current = component::player_state::IDLE;
        }
        if (idx < previous_positions.size() && previous_positions[idx]) {
            previous_positions[idx]->initialized = false;
        }
    }
}

void register_components(registry &reg)
{
    register_engine_components(reg);
    reg.register_component<component::state>();
    reg.register_component<component::lives>();
    reg.register_component<component::damage>();
    reg.register_component<component::arena_bounds>();
    reg.register_component<component::spawn_point>();
    reg.register_component<component::eliminated>();
    reg.register_component<component::input_actions>();
    reg.register_component<component::move_stats>();
    reg.register_component<component::item>();
    reg.register_component<component::boost>();
    reg.register_component<component::held_item>();
    reg.register_component<component::bomb>();
}

void register_physics_systems(registry &reg)
{
    if (!reg.has_resource<explosion_log>()) {
        reg.set_resource<explosion_log>();
    }
    register_snapshot_system(reg);
    reg.add_system<component::boost>(boost_system);
    reg.add_system<component::velocity, component::bomb>(bomb_prepare_system);
    reg.add_system<component::input_actions, component::move_stats, component::state,
        component::grounded, component::velocity, component::boost>(input_system);
    reg.add_system<component::input_actions, component::state, component::grounded,
        component::drop_through>(drop_input_system);
    register_engine_systems(reg);
    reg.add_system<component::position, component::velocity, component::collider, component::lives,
        component::spawn_point, component::arena_bounds, component::damage, component::state,
        component::previous_position>(ko_system);
    reg.add_system<component::position, component::collider, component::item, component::lives,
        component::damage, component::boost, component::held_item>(pickup_system);
    reg.add_system<component::position, component::velocity, component::collider, component::grounded,
        component::bomb, component::lives>(bomb_system);
}
