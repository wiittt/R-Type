/*
** EPITECH PROJECT, 2026
** test_items
** File description:
** items config, spawner, pickup and boosts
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
    auto count_items(registry &reg) -> int {
        int count = 0;
        for (auto &&[thing] : zipper(reg.get_components<component::item>())) { (void)thing; ++count; }
        return count;
    }
    auto make_player(registry &reg, float damage) -> entity_t {
        entity_t player = reg.spawn_entity();
        reg.add_component(player, component::position{vec2{100.F, 100.F}});
        reg.add_component(player, component::velocity{});
        reg.add_component(player, component::collider{.size=vec2{50.F, 80.F}, .offset=vec2{}});
        reg.add_component(player, component::grounded{});
        reg.add_component(player, component::gravity_scale{0.F});
        reg.add_component(player, component::input_actions{});
        reg.add_component(player, component::move_stats{});
        reg.add_component(player, component::state{});
        reg.add_component(player, component::lives{3});
        reg.add_component(player, component::damage{damage});
        return player;
    }
    void drop_item(registry &reg, component::item data) {
        entity_t thing = reg.spawn_entity();
        reg.add_component(thing, component::position{vec2{110.F, 110.F}});
        reg.add_component(thing, component::collider{.size=vec2{20.F, 20.F}, .offset=vec2{}});
        reg.add_component(thing, data);
    }
}

int main()
{
    //? --- Config ---
    auto none = items_loader::parse_items("{}");
    check(none.items.empty() && none.spawn.max_active == 2, "defaults: no items, max_active 2");
    auto cfg = items_loader::parse_items(R"({"spawn": {"max_active": 3}, "items": [
        {"name": "heal", "effect": "heal", "value": 30},
        {"name": "fast", "effect": "speed", "value": 2, "duration": 5, "width": 40}]})");
    check(cfg.spawn.max_active == 3 && cfg.items.size() == 2, "config: read");
    check(cfg.items[1].effect == component::item_effect::SPEED && cfg.items[1].width == 40.F, "config: effect and size");
    check(rejects(R"({"loot": []})"), "unknown root field");
    check(rejects(R"({"items": [{"name": "a", "effect": "fly", "value": 2}]})"), "unknown effect");
    check(rejects(R"({"items": [{"name": "a", "effect": "heal", "value": 0}]})"), "heal value 0");
    check(rejects(R"({"items": [{"name": "a", "effect": "speed", "value": 1, "duration": 5}]})"), "boost multiplier <= 1");
    check(rejects(R"({"items": [{"name": "a", "effect": "speed", "value": 2}]})"), "boost without duration");
    check(rejects(R"({"items": [{"name": "a", "effect": "heal", "value": 5}, {"name": "a", "effect": "heal", "value": 5}]})"), "duplicate name");
    check(rejects(R"({"items": [{"effect": "heal", "value": 5}]})"), "missing name");
    check(rejects(R"({"spawn": {"interval_min": 5, "interval_max": 2}})"), "interval max < min");
    check(rejects(R"({"spawn": {"max_active": 0}})"), "max_active 0");
    check(rejects(R"({"spawn": {"max_active": 1.5}})"), "max_active not an integer");
    check(rejects(R"({"items": {}})"), "items not an array");

    //? --- Spawner ---
    registry reg;
    register_components(reg);
    register_physics_systems(reg);
    auto spawn_cfg = items_loader::parse_items(R"({"spawn": {"interval_min": 10, "interval_max": 10, "max_active": 2},
        "items": [{"name": "heal", "effect": "heal", "value": 30, "width": 30}]})");
    item_spawner spawner(spawn_cfg, item_area{.x_min=100.F, .x_max=500.F, .y=0.F}, 42);
    spawner.update(reg, 9.9F);
    check(count_items(reg) == 0, "spawner: nothing before the interval");
    spawner.update(reg, 0.2F);
    check(count_items(reg) == 1, "spawner: one item after 10 s");
    for (auto &&[pos, thing] : zipper(reg.get_components<component::position>(), reg.get_components<component::item>())) {
        check(pos.p.x >= 100.F && pos.p.x <= 470.F && pos.p.y == 0.F, "spawner: inside the area");
        check(thing.value == 30.F, "spawner: item data copied");
    }
    spawner.update(reg, 10.F);
    check(count_items(reg) == 2, "spawner: second item");
    spawner.update(reg, 10.F);
    check(count_items(reg) == 2, "spawner: max_active respected");
    item_spawner::clear(reg);
    check(count_items(reg) == 0, "spawner: clear");
    item_spawner empty_spawner(items_config{}, item_area{}, 1);
    empty_spawner.update(reg, 100.F);
    check(count_items(reg) == 0, "spawner: no definitions, no item");

    //? --- Pickup: soin ---
    registry world;
    register_components(world);
    register_physics_systems(world);
    entity_t hurt = make_player(world, 50.F);
    drop_item(world, component::item{.effect=component::item_effect::HEAL, .value=30.F, .duration=0.F, .kind=0});
    world.run_systems(TICK);
    check(world.get_components<component::damage>()[hurt]->percentage == 20.F, "heal: 50% - 30 = 20%");
    check(count_items(world) == 0, "heal: item consumed");
    drop_item(world, component::item{.effect=component::item_effect::HEAL, .value=30.F, .duration=0.F, .kind=0});
    world.run_systems(TICK);
    check(world.get_components<component::damage>()[hurt]->percentage == 0.F, "heal: never below 0%");

    //? --- Pickup: un objet loin du joueur reste ---
    registry far_world;
    register_components(far_world);
    register_physics_systems(far_world);
    (void)make_player(far_world, 10.F);
    entity_t far_item = far_world.spawn_entity();
    far_world.add_component(far_item, component::position{vec2{900.F, 900.F}});
    far_world.add_component(far_item, component::collider{.size=vec2{20.F, 20.F}, .offset=vec2{}});
    far_world.add_component(far_item, component::item{.effect=component::item_effect::HEAL, .value=30.F, .duration=0.F, .kind=0});
    far_world.run_systems(TICK);
    check(count_items(far_world) == 1, "pickup: far item stays");

    //? --- Boost de vitesse ---
    registry boosted;
    register_components(boosted);
    register_physics_systems(boosted);
    entity_t runner = make_player(boosted, 0.F);
    boosted.get_components<component::input_actions>()[runner]->right = true;
    boosted.run_systems(TICK);
    check(boosted.get_components<component::velocity>()[runner]->v.x == 400.F, "no boost: run speed 400");
    drop_item(boosted, component::item{.effect=component::item_effect::SPEED, .value=2.F, .duration=1.F, .kind=1});
    boosted.run_systems(TICK);   // ramassé en fin de tick
    boosted.run_systems(TICK);   // effet visible au tick suivant
    check(boosted.get_components<component::velocity>()[runner]->v.x == 800.F, "speed boost x2: 800");
    for (int tick = 0; tick < 100; ++tick) {
        boosted.run_systems(TICK);
    }
    auto const &state = *boosted.get_components<component::boost>()[runner];
    check(state.speed_mult == 1.F && state.speed_left == 0.F, "speed boost: expired after 1 s");
    check(boosted.get_components<component::velocity>()[runner]->v.x == 400.F, "speed back to 400 after the boost");

    if (failures == 0) std::cout << "test_items: all passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
