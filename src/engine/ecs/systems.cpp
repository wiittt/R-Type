/*
** EPITECH PROJECT, 2026
** systems
** File description:
** define the components behavior
*/

#include <algorithm>
#include <utility>
#include "engine/ecs/sparse_array.hpp"
#include "components/components.hpp"
#include "engine/ecs/zipper_iterator.hpp"
#include "engine/ecs/registry.hpp"
#include "engine/ecs/systems.hpp"
#include "engine/physics/aabb.hpp"

namespace {
    // Rectangle monde du corps physique d'une entité.
    aabb body_box(vec2 pos, component::collider const &c)
    {
        return make_aabb(pos, c.offset, c.size);
    }
}

void input_system(registry &,
    sparse_array<component::input_actions> const &inputs,
    sparse_array<component::move_stats> const &stats,
    sparse_array<component::state> const &states,
    sparse_array<component::grounded> const &grounds,
    sparse_array<component::velocity> &velocities)
{
    for (auto &&[in, st, s, g, vel] : zipper(inputs, stats, states, grounds, velocities)) {
        if (s.state == component::player_state::HIT)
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
    sparse_array<component::velocity> const &velocities,
    sparse_array<component::collider> const &colliders)
{
    for (auto &&[i, pos, vel] : indexed_zipper(positions, velocities)) {
        if (i < colliders.size() && colliders[i])
            continue;
        pos.p += vel.v * r.dt();
    }
}

void move_and_collide_system(registry &r,
    sparse_array<component::position> &positions,
    sparse_array<component::velocity> &velocities,
    sparse_array<component::collider> const &colliders,
    sparse_array<component::grounded> &grounds,
    sparse_array<component::solid> const &solids)
{
    for (auto &&[pos, vel, col, ground] : zipper(positions, velocities, colliders, grounds)) {
        ground.grounded = false;

        pos.p.x += vel.v.x * r.dt();
        for (auto &&[wpos, wcol, wsolid] : zipper(std::as_const(positions), colliders, solids)) {
            aabb me = body_box(pos.p, col); 
            aabb wall = body_box(wpos.p, wcol);

            if (!overlaps(me, wall))
                continue;
            if (vel.v.x > 0.f)
                pos.p.x = wall.left - (col.offset.x + col.size.x);
            else if (vel.v.x < 0.f)
                pos.p.x = wall.right - col.offset.x;
            vel.v.x = 0.f;
        }

        pos.p.y += vel.v.y * r.dt();
        for (auto &&[wpos, wcol, wsolid] : zipper(std::as_const(positions), colliders, solids)) {
            aabb me = body_box(pos.p, col);
            aabb wall = body_box(wpos.p, wcol);

            if (!overlaps(me, wall))
                continue;
            if (vel.v.y > 0.f) {
                pos.p.y = wall.top - (col.offset.y + col.size.y);
                ground.grounded = true;
            } else if (vel.v.y < 0.f) {
                pos.p.y = wall.bottom - col.offset.y;
            }
            vel.v.y = 0.f;
        }
    }
}

void lifetime_system(registry &r, sparse_array<component::lifetime> &lifetimes)
{
    for (auto &&[i, life] : indexed_zipper(lifetimes)) {
        life.live_time -= r.dt();
        if (life.live_time <= 0.f)
            r.kill_entity_later(r.entity_from_index(i));
    }
}

void hit_report_system(registry &,
    sparse_array<component::position> const &positions,
    sparse_array<component::hit_box> const &hit_boxes,
    sparse_array<component::collider> const &colliders,
    sparse_array<component::owner> const &owners,
    sparse_array<component::touches> &touches)
{
    for (auto &&[i, pos, hb, report] : indexed_zipper(positions, hit_boxes, touches)) {
        aabb attack = make_aabb(pos.p, hb.offset, hb.size);

        report.victims.clear();
        for (auto &&[j, vpos, vcol] : indexed_zipper(positions, colliders)) {
            if (j == i)
                continue;
            if (i < owners.size() && owners[i] && owners[i]->id == j)
                continue;
            if (overlaps(attack, body_box(vpos.p, vcol)))
                report.victims.push_back(j);
        }
    }
}

void register_components(registry &r)
{
    r.register_component<component::position>();
    r.register_component<component::velocity>();
    r.register_component<component::gravity_scale>();
    r.register_component<component::grounded>();
    r.register_component<component::collider>();
    r.register_component<component::solid>();
    r.register_component<component::one_way>();
    r.register_component<component::hit_box>();
    r.register_component<component::owner>();
    r.register_component<component::touches>();
    r.register_component<component::lifetime>();
    r.register_component<component::state>();
    r.register_component<component::lives>();
    r.register_component<component::damage>();
    r.register_component<component::arena_bounds>();
    r.register_component<component::input_actions>();
    r.register_component<component::move_stats>();
}

void register_physics_systems(registry &r)
{
    r.add_system<component::input_actions, component::move_stats, component::state,
        component::grounded, component::velocity>(input_system);
    r.add_system<component::velocity, component::gravity_scale>(gravity_system);
    r.add_system<component::position, component::velocity, component::collider,
        component::grounded, component::solid>(move_and_collide_system);
    r.add_system<component::position, component::velocity, component::collider>(position_system);
    r.add_system<component::lifetime>(lifetime_system);
    r.add_system<component::position, component::hit_box, component::collider,
        component::owner, component::touches>(hit_report_system);
}
