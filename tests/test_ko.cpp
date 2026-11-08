/*
** EPITECH PROJECT, 2026
** test_ko
** File description:
** leaving the arena: lives, respawn, elimination
*/

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iostream>

#include "game/game_systems.hpp"

#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ \
    << " " #cond "\n"; std::exit(1); } } while (0)

namespace {
    constexpr float DT = 1.F / 60.F;
    constexpr float ARENA_MIN_X = 0.F;
    constexpr float ARENA_MIN_Y = 0.F;
    constexpr float ARENA_MAX_X = 1000.F;
    constexpr float ARENA_MAX_Y = 600.F;
    constexpr float PLAYER_HALF_SIZE = 10.F;
    constexpr float SPRITE_HALF_SIZE = 10.F;
    constexpr vec2 SPAWN{500.F, 100.F};
    constexpr float START_INSIDE_X = 100.F;
    constexpr float START_INSIDE_Y = 100.F;
    constexpr float START_LEFT_X = -4.F;
    constexpr float START_RIGHT_X = 1200.F;
    constexpr float START_LEFT_EXIT_X = -300.F;
    constexpr float START_BELOW_Y = 900.F;
    constexpr float START_ABOVE_Y = -300.F;
    constexpr float START_FAR_AWAY_X = 5000.F;
    constexpr float START_FAR_AWAY_Y = 5000.F;
    constexpr float START_RESPAWN_X = 500.F;
    constexpr float START_RESPAWN_Y = 300.F;
    constexpr float PLAYER_VELOCITY_X = 300.F;
    constexpr float PLAYER_VELOCITY_Y = -200.F;
    constexpr float DAMAGE_PERCENTAGE = 85.F;
    constexpr int LIVES_START = 3;
    constexpr int RESPAWN_TICKS = 30;
    constexpr int PLAYER_ELIMINATED_LIVES = 1;
    constexpr int ZERO_LIVES = 0;
    constexpr int LIVES_AFTER_EXIT = 2;
    constexpr int ONE_LIFE = 1;
    constexpr float ZERO_VELOCITY = 0.F;

    struct world {
        registry reg;
        std::size_t player = 0;
    };

    void setup(world &w, vec2 start, int lives, bool with_arena = true)
    {
        register_components(w.reg);
        register_physics_systems(w.reg);
        if (with_arena) {
            auto arena = w.reg.spawn_entity();
            w.reg.add_component(arena, component::arena_bounds{.min=vec2{ARENA_MIN_X, ARENA_MIN_Y}, .max=vec2{ARENA_MAX_X, ARENA_MAX_Y}});
        }
        auto const ent = w.reg.spawn_entity();

        w.player = ent;
        w.reg.add_component(ent, component::position{start});
        w.reg.add_component(ent, component::previous_position{.p=vec2{}, .initialized=true});
        w.reg.add_component(ent, component::velocity{vec2{PLAYER_VELOCITY_X, PLAYER_VELOCITY_Y}});
        w.reg.add_component(ent, component::gravity_scale{0.F});
        w.reg.add_component(ent, component::collider{.size=vec2{PLAYER_HALF_SIZE * 2.F, SPRITE_HALF_SIZE * 2.F}, .offset=vec2{}});
        w.reg.add_component(ent, component::grounded{});
        w.reg.add_component(ent, component::state{component::player_state::HIT});
        w.reg.add_component(ent, component::move_stats{});
        w.reg.add_component(ent, component::input_actions{});
        w.reg.add_component(ent, component::lives{lives});
        w.reg.add_component(ent, component::damage{DAMAGE_PERCENTAGE});
        w.reg.add_component(ent, component::spawn_point{SPAWN});
    }

    auto lives_of(world &worldState) -> int { return worldState.reg.get_components<component::lives>()[worldState.player]->count; }
    auto pos_of(world &worldState) -> vec2 { return worldState.reg.get_components<component::position>()[worldState.player]->p; }

    void test_inside_the_arena_nothing_happens()
    {
        world worldState;
        setup(worldState, vec2{START_INSIDE_X, START_INSIDE_Y}, LIVES_START);
        worldState.reg.get_components<component::velocity>()[worldState.player]->v = vec2{};
        worldState.reg.run_systems(DT);
        CHECK(lives_of(worldState) == LIVES_START);
        CHECK(pos_of(worldState).x == START_INSIDE_X);
    }

    void test_only_the_center_counts()
    {
        world worldState;
        setup(worldState, vec2{START_LEFT_X, START_INSIDE_Y}, LIVES_START);
        worldState.reg.get_components<component::velocity>()[worldState.player]->v = vec2{};
        worldState.reg.run_systems(DT);
        CHECK(lives_of(worldState) == LIVES_START);
    }

    void test_leaving_costs_a_life_and_respawns()
    {
        for (vec2 start : {vec2{START_RIGHT_X, START_RESPAWN_Y}, vec2{START_LEFT_EXIT_X, START_RESPAWN_Y},
            vec2{START_RESPAWN_X, START_BELOW_Y}, vec2{START_RESPAWN_X, START_ABOVE_Y}}) {
            world w;
            setup(w, start, LIVES_START);
            w.reg.run_systems(DT);
            CHECK(lives_of(w) == LIVES_AFTER_EXIT);
            CHECK(pos_of(w).x == SPAWN.x && pos_of(w).y == SPAWN.y);
            auto const &vel = w.reg.get_components<component::velocity>()[w.player]->v;
            CHECK(vel.x == ZERO_VELOCITY && vel.y == ZERO_VELOCITY);
            CHECK(w.reg.get_components<component::damage>()[w.player]->percentage == ZERO_VELOCITY);
            CHECK(w.reg.get_components<component::state>()[w.player]->current == component::player_state::IDLE);
            CHECK(!w.reg.get_components<component::previous_position>()[w.player]->initialized);
        }
    }

    void test_one_life_per_exit()
    {
        world w;
        setup(w, vec2{START_RIGHT_X, START_RESPAWN_Y}, LIVES_START);
        for (int tick = 0; tick < RESPAWN_TICKS; ++tick) {
            w.reg.run_systems(DT);
        }
        CHECK(lives_of(w) == LIVES_AFTER_EXIT);
    }

    void test_last_life_eliminates()
    {
        world w;
        setup(w, vec2{START_RIGHT_X, START_RESPAWN_Y}, PLAYER_ELIMINATED_LIVES);
        w.reg.run_systems(DT);
        CHECK(lives_of(w) == ZERO_LIVES);
        CHECK(w.reg.get_components<component::eliminated>()[w.player].has_value());
        CHECK(pos_of(w).x > ARENA_MAX_X);
        for (int tick = 0; tick < RESPAWN_TICKS; ++tick) {
            w.reg.run_systems(DT);
        }
        CHECK(lives_of(w) == ZERO_LIVES);
    }

    void test_eliminated_ignores_input()
    {
        world w;
        setup(w, vec2{START_RIGHT_X, START_RESPAWN_Y}, PLAYER_ELIMINATED_LIVES);
        w.reg.run_systems(DT);
        w.reg.get_components<component::state>()[w.player]->current = component::player_state::IDLE;
        w.reg.get_components<component::input_actions>()[w.player]->right = true;
        w.reg.run_systems(DT);
        CHECK(w.reg.get_components<component::velocity>()[w.player]->v.x == ZERO_VELOCITY);
    }

    void test_no_arena_no_ko()
    {
        world w;
        setup(w, vec2{START_FAR_AWAY_X, START_FAR_AWAY_Y}, LIVES_START, false);
        w.reg.run_systems(DT);
        CHECK(lives_of(w) == LIVES_START);
    }
}

int main()
{
    test_inside_the_arena_nothing_happens();
    test_only_the_center_counts();
    test_leaving_costs_a_life_and_respawns();
    test_one_life_per_exit();
    test_last_life_eliminates();
    test_eliminated_ignores_input();
    test_no_arena_no_ko();
    std::cout << "ko: OK\n";
    return 0;
}
