/*
** EPITECH PROJECT, 2026
** item_systems
** File description:
** items: spawning, pickup and boosts
*/

#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include "engine/ecs/zipper_iterator.hpp"
#include "engine/physics/aabb.hpp"
#include "game/item_systems.hpp"

namespace {
    constexpr float HALF = 0.5F;

    struct candidate {
        std::size_t idx;
        aabb box;
        component::item data;
    };

    //? Applique l'effet ; 'boost' est le boost du joueur (existant ou à créer).
    void apply_item(component::item const &item, component::damage &dmg, component::boost &boost)
    {
        switch (item.effect) {
            case component::item_effect::HEAL:
                dmg.percentage = std::max(0.F, dmg.percentage - item.value);
                break;
            case component::item_effect::SPEED:
                boost.speed_mult = item.value;
                boost.speed_left = item.duration;
                break;
            case component::item_effect::JUMP:
                boost.jump_mult = item.value;
                boost.jump_left = item.duration;
                break;
            case component::item_effect::BOMB:
                break; // rangée dans held_item par pickup_system
        }
    }

    auto can_be_hit(std::size_t idx, component::lives const &life,
        sparse_array<component::eliminated> const &out) -> bool
    {
        return life.count > 0 && !(idx < out.size() && out[idx]);
    }

    auto distance_to_box(vec2 point, aabb const &box) -> float
    {
        float const dist_x = std::max({box.left - point.x, 0.F, point.x - box.right});
        float const dist_y = std::max({box.top - point.y, 0.F, point.y - box.bottom});

        return std::hypot(dist_x, dist_y);
    }

    //? Rebond : murs d'abord (x bloqué par un solide), puis sol. Chaque rebond garde 'bounce' de la vitesse.
    void bounce_off_world(component::velocity &vel, component::grounded const &ground, component::bomb const &thing)
    {
        if (thing.prev_velocity.x != 0.F && vel.v.x == 0.F) {
            vel.v.x = -thing.prev_velocity.x * thing.bounce;
        }
        if (ground.on_ground && thing.prev_velocity.y > 0.F) {
            float const speed = thing.prev_velocity.y * thing.bounce;

            vel.v.y = speed >= BOMB_MIN_BOUNCE_SPEED ? -speed : 0.F;
            vel.v.x *= thing.bounce;
        }
    }
}

void boost_system(registry &reg, sparse_array<component::boost> &boosts)
{
    for (auto &&[active] : zipper(boosts)) {
        active.speed_left = std::max(0.F, active.speed_left - reg.dt());
        active.jump_left = std::max(0.F, active.jump_left - reg.dt());
        if (active.speed_left <= 0.F) {
            active.speed_mult = 1.F;
        }
        if (active.jump_left <= 0.F) {
            active.jump_mult = 1.F;
        }
    }
}

void pickup_system(registry &reg,
    sparse_array<component::position> const &positions,
    sparse_array<component::collider> const &colliders,
    sparse_array<component::item> const &items,
    sparse_array<component::lives> const &lives,
    sparse_array<component::damage> &damages,
    sparse_array<component::boost> &boosts,
    sparse_array<component::held_item> const &held)
{
    std::vector<candidate> found;
    std::unordered_set<std::size_t> granted; // joueurs qui reçoivent un objet tenu ce tick
    std::unordered_map<std::size_t, component::boost> created; // joueurs sans boost : ajoutés après la boucle
    auto const &out = reg.get_components<component::eliminated>();

    for (auto &&[idx, pos, col, data] : indexed_zipper(positions, colliders, items)) {
        found.push_back({idx, make_aabb({.pos=pos.p, .offset=col.offset, .size=col.size}), data});
    }
    for (auto const &thing : found) {
        for (auto &&[pidx, ppos, pcol, plives, pdmg] : indexed_zipper(positions, colliders, lives, damages)) {
            if (plives.count <= 0 || (pidx < out.size() && out[pidx])) {
                continue;
            }
            if (!overlaps(thing.box, make_aabb({.pos=ppos.p, .offset=pcol.offset, .size=pcol.size}))) {
                continue;
            }
            if (thing.data.effect == component::item_effect::BOMB) {
                if ((pidx < held.size() && held[pidx]) || granted.contains(pidx)) {
                    continue; // il tient déjà un objet : celui-ci reste au sol
                }
                granted.insert(pidx);
                reg.add_component_later(registry::entity_from_index(pidx), component::held_item{thing.data.kind});
            } else if (pidx < boosts.size() && boosts[pidx]) {
                apply_item(thing.data, pdmg, *boosts[pidx]);
            } else {
                apply_item(thing.data, pdmg, created[pidx]);
            }
            reg.kill_entity_later(registry::entity_from_index(thing.idx));
            break;
        }
    }
    for (auto const &entry : created) {
        reg.add_component_later(registry::entity_from_index(entry.first), component::boost{entry.second});
    }
}

void bomb_prepare_system(registry & /*reg*/,
    sparse_array<component::velocity> const &velocities,
    sparse_array<component::bomb> &bombs)
{
    for (auto &&[vel, thing] : zipper(velocities, bombs)) {
        thing.prev_velocity = vel.v;
    }
}

void bomb_system(registry &reg,
    sparse_array<component::position> const &positions,
    sparse_array<component::velocity> &velocities,
    sparse_array<component::collider> const &colliders,
    sparse_array<component::grounded> const &grounds,
    sparse_array<component::bomb> &bombs,
    sparse_array<component::lives> const &lives)
{
    auto const &out = reg.get_components<component::eliminated>();
    auto &log = reg.get_resource<explosion_log>();

    for (auto &&[idx, pos, vel, col, ground, thing] : indexed_zipper(positions, velocities, colliders, grounds, bombs)) {
        bounce_off_world(vel, ground, thing);
        thing.fuse_left -= reg.dt();
        thing.arm_left -= reg.dt();
        aabb const body = make_aabb({.pos=pos.p, .offset=col.offset, .size=col.size});
        bool const armed = thing.arm_left <= 0.F;
        bool triggered = thing.fuse_left <= 0.F;

        for (auto &&[pidx, ppos, pcol, plives] : indexed_zipper(positions, colliders, lives)) {
            if (can_be_hit(pidx, plives, out) && (armed || pidx != thing.owner)
                && overlaps(body, make_aabb({.pos=ppos.p, .offset=pcol.offset, .size=pcol.size}))) {
                triggered = true;
            }
        }
        if (!triggered) {
            continue;
        }
        vec2 const center{(body.left + body.right) * HALF, (body.top + body.bottom) * HALF};
        for (auto &&[pidx, ppos, pcol, plives] : indexed_zipper(positions, colliders, lives)) {
            aabb const target = make_aabb({.pos=ppos.p, .offset=pcol.offset, .size=pcol.size});

            if (!can_be_hit(pidx, plives, out) || (!armed && pidx == thing.owner)
                || distance_to_box(center, target) > thing.radius) {
                continue;
            }
            log.hits.push_back({.victim=pidx, .owner=thing.owner, .toward_left=(target.left + target.right) * HALF < center.x,
                .box=component::hit_box{vec2{}, vec2{}, thing.damage, thing.knockback, thing.knockback_scale}});
        }
        reg.kill_entity_later(registry::entity_from_index(idx));
    }
}

auto take_explosions(registry &reg) -> std::vector<explosion_hit>
{
    return std::exchange(reg.get_resource<explosion_log>().hits, {});
}

auto throw_held_item(registry &reg, std::size_t thrower, bool facing_left, items_config const &config) -> bool
{
    auto &held = reg.get_components<component::held_item>();
    auto const &positions = reg.get_components<component::position>();
    auto const &colliders = reg.get_components<component::collider>();

    if (thrower >= held.size() || !held[thrower]) {
        return false;
    }
    std::size_t const kind = held[thrower]->kind;
    reg.remove_component<component::held_item>(registry::entity_from_index(thrower));
    if (kind >= config.items.size() || config.items[kind].effect != component::item_effect::BOMB
        || thrower >= positions.size() || !positions[thrower] || thrower >= colliders.size() || !colliders[thrower]) {
        return false; // définition disparue : l'objet est perdu, on ne reste pas bloqué
    }
    item_definition const &def = config.items[kind];
    vec2 const body_pos = positions[thrower]->p + colliders[thrower]->offset;
    vec2 const body_size = colliders[thrower]->size;
    float const start_x = facing_left ? body_pos.x - def.width : body_pos.x + body_size.x;
    float const side = facing_left ? -1.F : 1.F;
    entity_t const thing = reg.spawn_entity();

    reg.add_component(thing, component::position{vec2{start_x, body_pos.y + (body_size.y * BOMB_HEIGHT_RATIO)}});
    reg.add_component(thing, component::velocity{vec2{side * def.bomb.throw_speed, -def.bomb.throw_speed * BOMB_THROW_LIFT}});
    reg.add_component(thing, component::gravity_scale{});
    reg.add_component(thing, component::collider{vec2{def.width, def.height}, vec2{}});
    reg.add_component(thing, component::grounded{});
    reg.add_component(thing, component::bomb{.owner=thrower, .fuse_left=def.bomb.fuse, .arm_left=BOMB_ARM_TIME,
        .radius=def.bomb.radius, .damage=def.bomb.damage, .knockback=def.bomb.knockback,
        .knockback_scale=def.bomb.knockback_scale, .bounce=def.bomb.bounce, .prev_velocity={}});
    return true;
}

item_spawner::item_spawner(items_config config, item_area area, std::uint32_t seed)
    : m_config(std::move(config)), m_area(area), m_random(seed)
{
    m_timer = next_interval();
}

auto item_spawner::next_interval() -> float
{
    return std::uniform_real_distribution<float>(m_config.spawn.interval_min, m_config.spawn.interval_max)(m_random);
}

void item_spawner::update(registry &reg, float delta_time)
{
    if (m_config.items.empty()) {
        return;
    }
    m_timer -= delta_time;
    if (m_timer > 0.F) {
        return;
    }
    m_timer = next_interval();
    std::size_t active = 0;
    for (auto &&[thing] : zipper(reg.get_components<component::item>())) {
        (void)thing;
        ++active;
    }
    if (active < static_cast<std::size_t>(m_config.spawn.max_active)) {
        spawn(reg);
    }
}

void item_spawner::spawn(registry &reg)
{
    std::vector<float> weights;

    weights.reserve(m_config.items.size());
    for (auto const &def : m_config.items) {
        weights.push_back(def.weight);
    }
    auto const kind = static_cast<std::uint8_t>(std::discrete_distribution<std::size_t>(weights.begin(), weights.end())(m_random));
    item_definition const &def = m_config.items[kind];
    float const last_x = std::max(m_area.x_min, m_area.x_max - def.width);
    float const spot_x = std::uniform_real_distribution<float>(m_area.x_min, last_x)(m_random);
    entity_t const thing = reg.spawn_entity();

    reg.add_component(thing, component::position{vec2{spot_x, m_area.y}});
    reg.add_component(thing, component::velocity{});
    reg.add_component(thing, component::gravity_scale{});
    reg.add_component(thing, component::collider{vec2{def.width, def.height}, vec2{}});
    reg.add_component(thing, component::grounded{});
    reg.add_component(thing, component::lifetime{m_config.spawn.lifetime});
    reg.add_component(thing, component::item{def.effect, def.value, def.duration, kind});
}

void item_spawner::clear(registry &reg)
{
    std::vector<std::size_t> ids;
    std::vector<std::size_t> holders;

    for (auto &&[idx, thing] : indexed_zipper(reg.get_components<component::item>())) {
        (void)thing;
        ids.push_back(idx);
    }
    for (auto &&[idx, thing] : indexed_zipper(reg.get_components<component::bomb>())) {
        (void)thing;
        ids.push_back(idx);
    }
    for (auto &&[idx, thing] : indexed_zipper(reg.get_components<component::held_item>())) {
        (void)thing;
        holders.push_back(idx);
    }
    for (std::size_t idx : ids) {
        reg.kill_entity(registry::entity_from_index(idx));
    }
    for (std::size_t idx : holders) {
        reg.remove_component<component::held_item>(registry::entity_from_index(idx));
    }
}
