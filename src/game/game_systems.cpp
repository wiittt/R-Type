/*
** EPITECH PROJECT, 2026
** game_systems
** File description:
** Smash rules on top of the engine: input system and registration
*/

#include <cmath>
#include "engine/ecs/zipper_iterator.hpp"
#include "game/game_systems.hpp"

namespace {
    //? Rapproche 'value' de 'target' d'au plus 'max_delta' (sans dépasser la cible).
    auto approach(float value, float target, float max_delta) -> float
    {
        if (std::abs(target - value) <= max_delta) {
            return target;
        }
        return value + std::copysign(max_delta, target - value);
    }
}

void input_system(registry &reg,
    sparse_array<component::input_actions> const &inputs,
    sparse_array<component::move_stats> const &stats,
    sparse_array<component::state> const &states,
    sparse_array<component::grounded> const &grounds,
    sparse_array<component::velocity> &velocities)
{
    for (auto &&[input, speeds, status, ground, vel] : zipper(inputs, stats, states, grounds, velocities)) {
        if (status.state == component::player_state::HIT) {
            vel.v.x = approach(vel.v.x, 0.F, speeds.drag * reg.dt());
            continue;
        }
        auto const direction = static_cast<float>(input.right) - static_cast<float>(input.left);
        bool const launched = std::abs(vel.v.x) > speeds.run_speed;
        bool const gliding = !ground.grounded && direction == 0.F;
        auto const rate = (launched || gliding) ? speeds.drag : speeds.accel;

        vel.v.x = approach(vel.v.x, direction * speeds.run_speed, rate * reg.dt());
        if (input.jump && ground.grounded) {
            vel.v.y = -speeds.jump_speed;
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
        if (status.state == component::player_state::HIT || !input.down || !ground.grounded) {
            continue;
        }
        drop.time_left = component::DEFAULT_DROP_TIME;
    }
}

void register_components(registry &reg)
{
    register_engine_components(reg);
    reg.register_component<component::state>();
    reg.register_component<component::lives>();
    reg.register_component<component::damage>();
    reg.register_component<component::arena_bounds>();
    reg.register_component<component::input_actions>();
    reg.register_component<component::move_stats>();
}

void register_physics_systems(registry &reg)
{
    register_snapshot_system(reg);
    reg.add_system<component::input_actions, component::move_stats, component::state,
        component::grounded, component::velocity>(input_system);
    reg.add_system<component::input_actions, component::state, component::grounded,
        component::drop_through>(drop_input_system);
    register_engine_systems(reg);
}
