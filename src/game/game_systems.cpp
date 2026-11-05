/*
** EPITECH PROJECT, 2026
** game_systems
** File description:
** Smash rules on top of the engine: input system and registration
*/

#include "engine/ecs/zipper_iterator.hpp"
#include "game/game_systems.hpp"

void input_system(registry & /*reg*/,
    sparse_array<component::input_actions> const &inputs,
    sparse_array<component::move_stats> const &stats,
    sparse_array<component::state> const &states,
    sparse_array<component::grounded> const &grounds,
    sparse_array<component::velocity> &velocities)
{
    for (auto &&[input, speeds, status, ground, vel] : zipper(inputs, stats, states, grounds, velocities)) {
        if (status.state == component::player_state::HIT) {
            continue;
        }
        auto const direction = static_cast<float>(input.right) - static_cast<float>(input.left);

        vel.v.x = direction * speeds.run_speed;
        if (input.jump && ground.grounded) {
            vel.v.y = -speeds.jump_speed;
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
    reg.register_component<component::input_actions>();
    reg.register_component<component::move_stats>();
}

void register_physics_systems(registry &reg)
{
    register_snapshot_system(reg);
    reg.add_system<component::input_actions, component::move_stats, component::state,
        component::grounded, component::velocity>(input_system);
    register_engine_systems(reg);
}
