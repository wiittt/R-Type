/*
** EPITECH PROJECT, 2026
** test_engine_standalone
** File description:
** the engine alone (no game header, no SFML, no Asio): physics, snapshot, draw list
*/

#include <cmath>
#include <cstdlib>
#include <iostream>

#include "engine/ecs/registry.hpp"
#include "engine/ecs/systems.hpp"
#include "engine/components/components.hpp"
#include "engine/render/draw_list.hpp"

#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ \
    << " " #cond "\n"; std::exit(1); } } while (0)

static auto near(float a, float b) -> bool { return std::fabs(a - b) < 0.01F; }

namespace {
    constexpr float DT = 1.F / 60.F;
    constexpr float FLOOR_Y = 500.F;
    constexpr float FLOOR_HEIGHT = 50.F;
    constexpr float FLOOR_WIDTH = 1000.F;
    constexpr float BALL_START_X = 100.F;
    constexpr float BALL_START_Y = 0.F;
    constexpr float BALL_SIZE = 10.F;
    constexpr float BALL_HALF_HEIGHT = 10.F;
    constexpr float HALF_ALPHA = 0.5F;
    constexpr float FULL_ALPHA = 1.F;
    constexpr float MID_FRAME_Y = 0.2778F;
    constexpr float FINAL_FRAME_Y = 0.5556F;
    constexpr int TICK_COUNT = 120;
    constexpr int DRAW_ITEM_COUNT = 1;
    constexpr int ZERO_ITERATION = 0;
}

int main()
{
    registry reg;

    register_engine_components(reg);
    register_snapshot_system(reg);
    register_engine_systems(reg);

    auto floor = reg.spawn_entity();
    reg.add_component(floor, component::position{vec2{0.F, FLOOR_Y}});
    reg.add_component(floor, component::collider{.size=vec2{FLOOR_WIDTH, FLOOR_HEIGHT}, .offset=vec2{}});
    reg.add_component(floor, component::solid{});

    auto ball = reg.spawn_entity();
    reg.add_component(ball, component::position{vec2{BALL_START_X, BALL_START_Y}});
    reg.add_component(ball, component::previous_position{});
    reg.add_component(ball, component::velocity{});
    reg.add_component(ball, component::gravity_scale{});
    reg.add_component(ball, component::collider{.size=vec2{BALL_SIZE, BALL_SIZE}, .offset=vec2{}});
    reg.add_component(ball, component::grounded{});
    reg.add_component(ball, component::sprite{});

    auto items = build_draw_list(reg, HALF_ALPHA);
    CHECK(items.size() == DRAW_ITEM_COUNT);
    CHECK(near(items[0].position.x, BALL_START_X) && near(items[0].position.y, BALL_START_Y));

    reg.run_systems(DT);
    items = build_draw_list(reg, HALF_ALPHA);
    CHECK(near(items[0].position.y, MID_FRAME_Y));
    items = build_draw_list(reg, FULL_ALPHA);
    CHECK(near(items[0].position.y, FINAL_FRAME_Y));

    for (int i = ZERO_ITERATION; i < TICK_COUNT; ++i) {
        reg.run_systems(DT);
    }
    auto const &pos = reg.get_components<component::position>();
    auto const &grd = reg.get_components<component::grounded>();
    CHECK(near(pos[ball]->p.y + BALL_HALF_HEIGHT, FLOOR_Y));
    CHECK(grd[ball]->on_ground);

    std::cout << "engine standalone: OK\n";
    return 0;
}
