/*
** EPITECH PROJECT, 2026
** systems
** File description:
** define the components behavior
*/

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>
#include "engine/ecs/sparse_array.hpp"
#include "components/components.hpp"
#include "engine/ecs/zipper_iterator.hpp"
#include "engine/ecs/registry.hpp"
#include "engine/ecs/systems.hpp"
#include "engine/physics/aabb.hpp"
#include "engine/physics/physics_config.hpp"
#include "engine/render/render_components.hpp"

namespace {
    //? Rectangle monde du corps physique d'une entité.
    auto body_box(vec2 pos, component::collider const &col) -> aabb
    {
        return make_aabb(aabb_config{.pos=pos, .offset=col.offset, .size=col.size});
    }

    //? Repousse l'entité hors du mur sur l'axe X et annule sa vitesse X.
    void push_out_x(component::position &pos, component::velocity &vel,
        component::collider const &col, aabb const &wall)
    {
        if (vel.v.x > 0.F) {
            pos.p.x = wall.left - (col.offset.x + col.size.x);
        } else if (vel.v.x < 0.F) {
            pos.p.x = wall.right - col.offset.x;
        }
        vel.v.x = 0.F;
    }

    //? Repousse l'entité hors du mur sur l'axe Y. Retourne true si elle atterrit dessus.
    auto push_out_y(component::position &pos, component::velocity &vel,
        component::collider const &col, aabb const &wall) -> bool
    {
        bool landed = false;

        if (vel.v.y > 0.F) {
            pos.p.y = wall.top - (col.offset.y + col.size.y);
            landed = true;
        } else if (vel.v.y < 0.F) {
            pos.p.y = wall.bottom - col.offset.y;
        }
        vel.v.y = 0.F;
        return landed;
    }
}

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

void gravity_system(registry &reg,
    sparse_array<component::velocity> &velocities,
    sparse_array<component::gravity_scale> const &scales)
{
    auto const &cfg = reg.get_resource<physics_config>();

    for (auto &&[vel, grav] : zipper(velocities, scales)) {
        vel.v.y += cfg.gravity * grav.scale * reg.dt();
        vel.v.y = std::min(vel.v.y, cfg.max_fall_speed);
    }
}

void position_system(registry &reg,
    sparse_array<component::position> &positions,
    sparse_array<component::velocity> const &velocities,
    sparse_array<component::collider> const &colliders)
{
    for (auto &&[idx, pos, vel] : indexed_zipper(positions, velocities)) {
        if (idx < colliders.size() && colliders[idx]) {
            continue;
        }
        pos.p += vel.v * reg.dt();
    }
}

void move_and_collide_system(registry &reg,
    sparse_array<component::position> &positions,
    sparse_array<component::velocity> &velocities,
    sparse_array<component::collider> const &colliders,
    sparse_array<component::grounded> &grounds,
    sparse_array<component::solid> const &solids)
{
    for (auto &&[pos, vel, col, ground] : zipper(positions, velocities, colliders, grounds)) {
        ground.grounded = false;

        pos.p.x += vel.v.x * reg.dt();
        for (auto &&[wpos, wcol, wsolid] : zipper(std::as_const(positions), colliders, solids)) {
            auto const wall = body_box(wpos.p, wcol);

            if (!overlaps(body_box(pos.p, col), wall)) {
                continue;
            }
            push_out_x(pos, vel, col, wall);
        }

        pos.p.y += vel.v.y * reg.dt();
        for (auto &&[wpos, wcol, wsolid] : zipper(std::as_const(positions), colliders, solids)) {
            auto const wall = body_box(wpos.p, wcol);

            if (!overlaps(body_box(pos.p, col), wall)) {
                continue;
            }
            if (push_out_y(pos, vel, col, wall)) {
                ground.grounded = true;
            }
        }
    }
}

void lifetime_system(registry &registry, sparse_array<component::lifetime> &lifetimes)
{
    for (auto &&[idx, life] : indexed_zipper(lifetimes)) {
        life.live_time -= registry.dt();
        if (life.live_time <= 0.F) {
            registry.kill_entity_later(registry::entity_from_index(idx));
        }
    }
}

void hit_report_system(registry & /*reg*/,
    sparse_array<component::position> const &positions,
    sparse_array<component::hit_box> const &hit_boxes,
    sparse_array<component::collider> const &colliders,
    sparse_array<component::owner> const &owners,
    sparse_array<component::touches> &touches)
{
    for (auto &&[idx, pos, hitbox, report] : indexed_zipper(positions, hit_boxes, touches)) {
        auto const attack = make_aabb(aabb_config{.pos=pos.p, .offset=hitbox.offset, .size=hitbox.size});
        std::optional<std::size_t> owner_id;

        if (idx < owners.size() && owners[idx]) {
            owner_id = owners[idx]->id;
        }
        report.victims.clear();
        for (auto &&[other_idx, vpos, vcol] : indexed_zipper(positions, colliders)) {
            if (other_idx == idx || other_idx == owner_id) {
                continue;
            }
            if (overlaps(attack, body_box(vpos.p, vcol))) {
                report.victims.push_back(other_idx);
            }
        }
    }
}

void snapshot_system(registry & /*reg*/,
    sparse_array<component::position> const &positions,
    sparse_array<component::previous_position> &previous_positions)
{
    for (auto &&[pos, prev_pos] : zipper(positions, previous_positions)) {
        prev_pos.p = pos.p;
        prev_pos.initialized = true;
    }
}

void register_components(registry &reg)
{
    reg.register_component<component::sprite>();
    reg.register_component<component::position>();
    reg.register_component<component::previous_position>();
    reg.register_component<component::velocity>();
    reg.register_component<component::gravity_scale>();
    reg.register_component<component::grounded>();
    reg.register_component<component::collider>();
    reg.register_component<component::solid>();
    reg.register_component<component::one_way>();
    reg.register_component<component::hit_box>();
    reg.register_component<component::owner>();
    reg.register_component<component::touches>();
    reg.register_component<component::lifetime>();
    reg.register_component<component::state>();
    reg.register_component<component::lives>();
    reg.register_component<component::damage>();
    reg.register_component<component::arena_bounds>();
    reg.register_component<component::input_actions>();
    reg.register_component<component::move_stats>();
}

void register_physics_systems(registry &reg)
{
    if (!reg.has_resource<physics_config>()) {
        reg.set_resource<physics_config>();
    }
    reg.add_system<component::position, component::previous_position>(snapshot_system);
    reg.add_system<component::input_actions, component::move_stats, component::state,
        component::grounded, component::velocity>(input_system);
    reg.add_system<component::velocity, component::gravity_scale>(gravity_system);
    reg.add_system<component::position, component::velocity, component::collider,
        component::grounded, component::solid>(move_and_collide_system);
    reg.add_system<component::position, component::velocity, component::collider>(position_system);
    reg.add_system<component::lifetime>(lifetime_system);
    reg.add_system<component::position, component::hit_box, component::collider,
        component::owner, component::touches>(hit_report_system);

}
