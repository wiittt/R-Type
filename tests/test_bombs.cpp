/*
** EPITECH PROJECT, 2026
** test_bombs
** File description:
** held items, thrown bombs: pickup, throw, bounce, explosion
*/

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include "engine/ecs/zipper_iterator.hpp"
#include "game/game_systems.hpp"
#include "game/item_systems.hpp"

namespace {
    int failures = 0;
    constexpr float TICK = 1.F / 60.F;

    void check(bool ok, char const *what) {
        if (!ok) { std::cerr << "FAIL: " << what << "\n"; ++failures; }
    }
    auto rejects(char const *text) -> bool {
        try { (void)items_loader::parse_items(text); } catch (std::runtime_error const &) { return true; }
        return false;
    }
    template <typename T>
    auto count_of(registry &reg) -> int {
        int count = 0;
        for (auto &&[thing] : zipper(reg.get_components<T>())) { (void)thing; ++count; }
        return count;
    }
    auto make_world() -> registry {
        registry reg;
        register_components(reg);
        register_physics_systems(reg);
        return reg;
    }
    auto make_player(registry &reg, vec2 where) -> std::size_t {
        entity_t player = reg.spawn_entity();
        reg.add_component(player, component::position{where});
        reg.add_component(player, component::velocity{});
        reg.add_component(player, component::collider{.size=vec2{50.F, 80.F}, .offset=vec2{}});
        reg.add_component(player, component::grounded{});
        reg.add_component(player, component::gravity_scale{0.F});
        reg.add_component(player, component::input_actions{});
        reg.add_component(player, component::move_stats{});
        reg.add_component(player, component::state{});
        reg.add_component(player, component::lives{3});
        reg.add_component(player, component::damage{});
        return player;
    }
    //? Bombe posée à la main (sans gravité sauf demande) pour tester une règle à la fois.
    auto make_bomb(registry &reg, vec2 where, std::size_t owner, float fuse, float gravity) -> std::size_t {
        entity_t thing = reg.spawn_entity();
        reg.add_component(thing, component::position{where});
        reg.add_component(thing, component::velocity{});
        reg.add_component(thing, component::gravity_scale{gravity});
        reg.add_component(thing, component::collider{.size=vec2{24.F, 24.F}, .offset=vec2{}});
        reg.add_component(thing, component::grounded{});
        reg.add_component(thing, component::bomb{.owner=owner, .fuse_left=fuse, .arm_left=BOMB_ARM_TIME, .radius=120.F,
            .damage=20.F, .knockback=600.F, .knockback_scale=10.F, .bounce=0.5F, .prev_velocity={}});
        return thing;
    }
    constexpr char const *BOMB_CONFIG = R"({"items": [{"name": "bomb", "effect": "bomb", "width": 24, "height": 24}]})";
}

int main()
{
    //? --- Config ---
    auto cfg = items_loader::parse_items(BOMB_CONFIG);
    check(cfg.items[0].effect == component::item_effect::BOMB && cfg.items[0].bomb.radius == 120.F, "config: bomb defaults");
    check(cfg.items[0].bomb.fuse == 4.F && cfg.items[0].bomb.bounce == 0.5F, "config: fuse 4, bounce 0.5");
    check(rejects(R"({"items": [{"name": "b", "effect": "bomb", "bounce": 1.5}]})"), "bounce > 1");
    check(rejects(R"({"items": [{"name": "b", "effect": "bomb", "radius": 0}]})"), "radius 0");
    check(rejects(R"({"items": [{"name": "b", "effect": "bomb", "fuse": 0}]})"), "fuse 0");
    check(rejects(R"({"items": [{"name": "h", "effect": "heal", "value": 5, "radius": 50}]})"), "bomb field on a heal");

    //? --- Ramassage : l'objet est tenu, un seul à la fois ---
    registry world = make_world();
    std::size_t const holder = make_player(world, vec2{100.F, 100.F});
    entity_t pick = world.spawn_entity();
    world.add_component(pick, component::position{vec2{110.F, 110.F}});
    world.add_component(pick, component::collider{.size=vec2{20.F, 20.F}, .offset=vec2{}});
    world.add_component(pick, component::item{.effect=component::item_effect::BOMB, .value=0.F, .duration=0.F, .kind=0});
    world.run_systems(TICK);
    check(world.get_components<component::held_item>()[holder].has_value(), "pickup: bomb is held");
    check(count_of<component::item>(world) == 0, "pickup: item consumed");
    entity_t second = world.spawn_entity();
    world.add_component(second, component::position{vec2{110.F, 110.F}});
    world.add_component(second, component::collider{.size=vec2{20.F, 20.F}, .offset=vec2{}});
    world.add_component(second, component::item{.effect=component::item_effect::BOMB, .value=0.F, .duration=0.F, .kind=0});
    world.run_systems(TICK);
    check(count_of<component::item>(world) == 1, "pickup: already holding => second bomb stays on the ground");

    //? --- Lancer ---
    check(!throw_held_item(world, holder + 100, false, cfg), "throw: nothing held => false");
    check(throw_held_item(world, holder, false, cfg), "throw: holding => true");
    check(!world.get_components<component::held_item>()[holder].has_value(), "throw: item removed from the player");
    check(count_of<component::bomb>(world) == 1, "throw: one bomb in the world");
    for (auto &&[pos, vel, thing] : zipper(world.get_components<component::position>(), world.get_components<component::velocity>(),
        world.get_components<component::bomb>())) {
        check(pos.p.x == 150.F && pos.p.y == 120.F, "throw right: starts at x 150 (body right), y 120");
        check(vel.v.x == 500.F && vel.v.y == -300.F, "throw right: speed (500, -300)");
        check(thing.owner == holder && thing.fuse_left == 4.F, "throw: owner and fuse copied");
    }
    check(world.get_components<component::held_item>().size() > 0 && !throw_held_item(world, holder, false, cfg), "throw: second throw refused");

    //? Lancer vers la gauche
    registry left_world = make_world();
    std::size_t const lefty = make_player(left_world, vec2{100.F, 100.F});
    left_world.add_component(registry::entity_from_index(lefty), component::held_item{0});
    check(throw_held_item(left_world, lefty, true, cfg), "throw left: true");
    for (auto &&[pos, vel, thing] : zipper(left_world.get_components<component::position>(), left_world.get_components<component::velocity>(),
        left_world.get_components<component::bomb>())) {
        (void)thing;
        check(pos.p.x == 76.F && vel.v.x == -500.F, "throw left: x 76 (100 - 24), speed -500");
    }

    //? --- Explosion au contact : seule la victime dans le rayon est touchée ---
    registry hit_world = make_world();
    std::size_t const victim = make_player(hit_world, vec2{100.F, 100.F});
    std::size_t const far_owner = make_player(hit_world, vec2{1000.F, 100.F});
    std::size_t const touching = make_bomb(hit_world, vec2{110.F, 110.F}, far_owner, 10.F, 0.F);
    hit_world.run_systems(TICK);
    auto hits = take_explosions(hit_world);
    check(hits.size() == 1 && hits[0].victim == victim && hits[0].owner == far_owner, "contact: one hit, on the victim");
    check(hits[0].box.base_damage == 20.F && hits[0].box.base_knockback == 600.F && hits[0].box.knockback_scale == 10.F,
        "contact: damage 20, knockback 600 + 10/%");
    check(!hits[0].toward_left, "contact: victim on the right of the bomb centre, pushed right");
    check(!hit_world.is_alive(registry::entity_from_index(touching)), "contact: bomb gone");
    check(take_explosions(hit_world).empty(), "take_explosions empties the log");

    //? --- Poussée dans le sens opposé à la bombe ---
    registry side_world = make_world();
    (void)make_player(side_world, vec2{100.F, 100.F});                  // centre x = 125
    (void)make_bomb(side_world, vec2{160.F, 110.F}, 999, 0.01F, 0.F);   // centre x = 172
    side_world.run_systems(TICK);
    auto side_hits = take_explosions(side_world);
    check(side_hits.size() == 1 && side_hits[0].toward_left, "direction: victim on the left of the bomb is pushed left");

    //? --- Le lanceur n'active pas sa bombe pendant le délai d'armement ---
    registry own_world = make_world();
    std::size_t const owner = make_player(own_world, vec2{100.F, 100.F});
    std::size_t const own_bomb = make_bomb(own_world, vec2{110.F, 110.F}, owner, 10.F, 0.F);
    own_world.run_systems(TICK);
    check(take_explosions(own_world).empty() && own_world.is_alive(registry::entity_from_index(own_bomb)), "arming: owner does not trigger it at once");
    for (int tick = 0; tick < 25; ++tick) { own_world.run_systems(TICK); }
    auto own_hits = take_explosions(own_world);
    check(own_hits.size() == 1 && own_hits[0].victim == owner, "armed: the owner can now trigger and be hit");

    //? --- Mèche : explose seule, sans victime ---
    registry fuse_world = make_world();
    (void)make_player(fuse_world, vec2{100.F, 100.F});
    std::size_t const lone = make_bomb(fuse_world, vec2{900.F, 900.F}, 0, 0.5F, 0.F);
    for (int tick = 0; tick < 20; ++tick) { fuse_world.run_systems(TICK); }
    check(fuse_world.is_alive(registry::entity_from_index(lone)), "fuse: still there after 20 ticks (0.33 s)");
    for (int tick = 0; tick < 15; ++tick) { fuse_world.run_systems(TICK); }
    check(!fuse_world.is_alive(registry::entity_from_index(lone)), "fuse: exploded after 0.5 s");
    check(take_explosions(fuse_world).empty(), "fuse: nobody in range, no hit");

    //? --- Rayon : dedans touché, dehors non ---
    registry radius_world = make_world();
    std::size_t const near_player = make_player(radius_world, vec2{560.F, 100.F});   // bord à 48 px du centre
    (void)make_player(radius_world, vec2{700.F, 100.F});                            // bord à 188 px
    (void)make_bomb(radius_world, vec2{500.F, 100.F}, 999, 0.01F, 0.F);
    radius_world.run_systems(TICK);
    auto radius_hits = take_explosions(radius_world);
    check(radius_hits.size() == 1 && radius_hits[0].victim == near_player, "radius: only the player within 120 px");

    //? --- Rebond sur le sol ---
    registry floor_world = make_world();
    entity_t floor = floor_world.spawn_entity();
    floor_world.add_component(floor, component::position{vec2{0.F, 500.F}});
    floor_world.add_component(floor, component::collider{.size=vec2{1000.F, 100.F}, .offset=vec2{}});
    floor_world.add_component(floor, component::solid{});
    std::size_t const ball = make_bomb(floor_world, vec2{100.F, 0.F}, 999, 30.F, 1.F);
    bool fell = false;
    bool bounced = false;
    for (int tick = 0; tick < 700; ++tick) {
        floor_world.run_systems(TICK);
        float const speed_y = floor_world.get_components<component::velocity>()[ball]->v.y;
        fell = fell || speed_y > 0.F;
        bounced = bounced || (fell && speed_y < 0.F);
    }
    check(bounced, "bounce: goes back up after hitting the floor");
    check(floor_world.get_components<component::velocity>()[ball]->v.y == 0.F, "bounce: comes to rest after 700 ticks");
    check(floor_world.get_components<component::position>()[ball]->p.y + 24.F <= 500.01F, "bounce: stays above the floor");

    //? --- Fin de combat : tout est nettoyé ---
    registry end_world = make_world();
    std::size_t const keeper = make_player(end_world, vec2{100.F, 100.F});
    end_world.add_component(registry::entity_from_index(keeper), component::held_item{0});
    (void)make_bomb(end_world, vec2{900.F, 900.F}, keeper, 10.F, 0.F);
    entity_t ground_item = end_world.spawn_entity();
    end_world.add_component(ground_item, component::item{.effect=component::item_effect::BOMB, .value=0.F, .duration=0.F, .kind=0});
    item_spawner::clear(end_world);
    check(count_of<component::bomb>(end_world) == 0 && count_of<component::item>(end_world) == 0
        && count_of<component::held_item>(end_world) == 0, "clear: bombs, items and held items gone");

    if (failures == 0) std::cout << "test_bombs: all passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
