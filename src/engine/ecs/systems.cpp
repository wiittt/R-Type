/*
** EPITECH PROJECT, 2026
** systems
** File description:
** define the components behavior
*/

#include "engine/ecs/sparse_array.hpp"
#include "components/components.hpp"
#include "engine/ecs/zipper_iterator.hpp"
#include "engine/ecs/registry.hpp"
#include "engine/ecs/systems.hpp"
#include "engine/ecs/zipper_iterator.hpp"
#include <algorithm>


void input_system(registry &,
    sparse_array<component::input_actions> const &inputs,
    sparse_array<component::move_stats> const &stats,
    sparse_array<component::state> const &states,
    sparse_array<component::grounded> const &grounds,
    sparse_array<component::velocity> &velocities)
{
    for (auto &&[in, st, s, g, vel] : zipper(inputs, stats, states, grounds, velocities)) {
        if (s.state == component::HIT)
            continue;
        vel.v.x = ((in.right ? 1.f : 0.f) - (in.left ? 1.f : 0.f)) * st.run_speed;
        if (in.jump && g.grounded)
            vel.v.y = -st.jump_speed;
    }
}

void gravity_system(registry &r,
    sparse_array<component::velocity> &velocities,
    sparse_array<component::gravity_scale> const &scales)
{
    for (auto &&[vel, gs] : zipper(velocities, scales)) {
        vel.v.y += component::GRAVITY * gs.scale * r.dt();
        vel.v.y = std::min(vel.v.y, component::MAX_FALL_SPEED);
    }
}

void position_system(registry &r,
    sparse_array<component::position> &positions,
    sparse_array<component::velocity> const &velocities)
{
    for (auto &&[pos, vel] : zipper(positions, velocities))
        pos.p += vel.v * r.dt();
}
