/*
** EPITECH PROJECT, 2026
** test_game_registration
** File description:
** the game layer on top of the engine: components, system order
*/

#include <cmath>
#include <cstdlib>
#include <iostream>

#include "game/game_systems.hpp"

#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ \
    << " " #cond "\n"; std::exit(1); } } while (0)

namespace {
    constexpr float TICK_RATE = 60.F;
    constexpr float DT = 1.F / TICK_RATE;
    constexpr float MOVE_SPEED = 400.F;
    constexpr float MOVE_PER_TICK = MOVE_SPEED / TICK_RATE;
    constexpr float PLAYER_HALF_SIZE = 10.F;
    constexpr float START_X = 0.F;
    constexpr float START_Y = 0.F;
}

int main()
{
    registry reg;

    register_components(reg);
    register_physics_systems(reg);

    // Every component of the catalogue (engine + game) is registered.
    (void) reg.get_components<component::position>();
    (void) reg.get_components<component::lives>();
    (void) reg.get_components<component::input_actions>();

    // input_system runs BEFORE the collision system: moved by 400/60 px in the SAME tick.
    auto player = reg.spawn_entity();
    reg.add_component(player, component::position{vec2{START_X, START_Y}});
    reg.add_component(player, component::velocity{});
    reg.add_component(player, component::gravity_scale{});
    reg.add_component(player, component::collider{.size=vec2{PLAYER_HALF_SIZE * 2.F, PLAYER_HALF_SIZE * 2.F}, .offset=vec2{}});
    reg.add_component(player, component::grounded{});
    reg.add_component(player, component::state{});
    reg.add_component(player, component::move_stats{});
    reg.add_component(player, component::input_actions{.right = true});

    reg.run_systems(DT);
    auto const &pos = reg.get_components<component::position>();
    CHECK(std::fabs(pos[player]->p.x - MOVE_PER_TICK) < 0.01F);

    std::cout << "game registration: OK\n";
    return 0;
}
