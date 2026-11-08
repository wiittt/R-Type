/*
** EPITECH PROJECT, 2026
** test_knockback_platforms
** File description:
** smooth knockback (no dead stop) and one-way platforms with drop-through
*/

#include <cmath>
#include <cstdlib>
#include <iostream>

#include "game/game_systems.hpp"

#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ \
    << " " #cond "\n"; std::exit(1); } } while (0)

namespace {
    constexpr float DT = 1.F / 60.F;
    constexpr float PLAYER_HALF_SIZE = 10.F;
    constexpr float PLATFORM_Y = 300.F;
    constexpr float PLATFORM_WIDTH = 200.F;
    constexpr float PLATFORM_HEIGHT = 20.F;
    constexpr float PLAYER_X_SPEED = 400.F;
    constexpr float KNOCKBACK_SPEED = 800.F;
    constexpr float KNOCKBACK_DRAG = 20.F;
    constexpr float PLAYER_HEIGHT = PLAYER_HALF_SIZE * 2.F; // bas du joueur = y + PLAYER_HEIGHT

    auto near(float leftValue, float rightValue) -> bool { return std::fabs(leftValue - rightValue) < 0.05F; }

    //? Un joueur 20x20 ; gravity = 0 pour isoler l'axe X.
    auto spawn_player(registry &reg, vec2 pos, float gravity) -> entity_t
    {
        auto ent = reg.spawn_entity();

        reg.add_component(ent, component::position{pos});
        reg.add_component(ent, component::velocity{});
        reg.add_component(ent, component::gravity_scale{gravity});
        reg.add_component(ent, component::collider{.size=vec2{PLAYER_HALF_SIZE * 2.F, PLAYER_HALF_SIZE * 2.F}, .offset=vec2{}});
        reg.add_component(ent, component::grounded{});
        reg.add_component(ent, component::state{});
        reg.add_component(ent, component::move_stats{});
        reg.add_component(ent, component::input_actions{});
        reg.add_component(ent, component::drop_through{});
        return ent;
    }

    void spawn_platform(registry &reg)
    {
        auto plat = reg.spawn_entity();

        reg.add_component(plat, component::position{vec2{0.F, PLATFORM_Y}});
        reg.add_component(plat, component::collider{vec2{PLATFORM_WIDTH, PLATFORM_HEIGHT}, vec2{}});
        reg.add_component(plat, component::one_way{});
    }

    void test_knockback_decays_smoothly()
    {
        registry reg;
        register_components(reg);
        register_physics_systems(reg);
        auto player = spawn_player(reg, vec2{0.F, 0.F}, 0.F);
        auto &velocityX = reg.get_components<component::velocity>()[player]->v.x;
        auto &state = reg.get_components<component::state>()[player]->current;

        // Launched at 800 px/s, in HIT, then back to IDLE with no input.
        velocityX = KNOCKBACK_SPEED;
        state = component::player_state::HIT;
        float previousVelocityX = velocityX;
        for (int tick = 0; tick < 10; ++tick) {
            reg.run_systems(DT);
            CHECK(near(previousVelocityX - velocityX, KNOCKBACK_DRAG));      // 1200 px/s² * dt: a steady slope, no jump
            previousVelocityX = velocityX;
        }
        state = component::player_state::IDLE;
        for (int tick = 0; tick < 25; ++tick) {
            reg.run_systems(DT);
            CHECK(velocityX > 0.F);                         // never snaps to 0 on the first free tick
            CHECK(previousVelocityX - velocityX <= KNOCKBACK_DRAG + 0.05F);          // never drops faster than the drag
            previousVelocityX = velocityX;
        }
        for (int tick = 0; tick < 20; ++tick) {
            reg.run_systems(DT);
        }
        CHECK(near(velocityX, 0.F));                        // and does come to rest eventually
    }

    void test_running_is_still_instant()
    {
        registry reg;
        register_components(reg);
        register_physics_systems(reg);
        auto player = spawn_player(reg, vec2{0.F, 0.F}, 0.F);

        reg.get_components<component::input_actions>()[player]->right = true;
        reg.run_systems(DT);
        CHECK(near(reg.get_components<component::velocity>()[player]->v.x, PLAYER_X_SPEED));
        reg.get_components<component::input_actions>()[player]->right = false;
        reg.get_components<component::grounded>()[player]->on_ground = true; // on the ground: stops at once
        reg.run_systems(DT);
        // grounded is rewritten by the collision system each tick: it is false again here (no floor)
        CHECK(reg.get_components<component::velocity>()[player]->v.x < 400.F);
    }

    void test_land_on_platform_from_above()
    {
        registry reg;
        register_components(reg);
        register_physics_systems(reg);
        spawn_platform(reg);
        auto player = spawn_player(reg, vec2{50.F, 200.F}, 1.F);

        for (int tick = 0; tick < 120; ++tick) {
            reg.run_systems(DT);
        }
        CHECK(near(reg.get_components<component::position>()[player]->p.y + PLAYER_HEIGHT, PLATFORM_Y));
        CHECK(reg.get_components<component::grounded>()[player]->on_ground);
    }

    void test_pass_through_from_below()
    {
        registry reg;
        register_components(reg);
        register_physics_systems(reg);
        spawn_platform(reg);
        auto player = spawn_player(reg, vec2{50.F, 340.F}, 1.F);

        reg.get_components<component::velocity>()[player]->v.y = -900.F;
        for (int tick = 0; tick < 12; ++tick) {          // 0.2 s: well above the platform
            reg.run_systems(DT);
        }
        CHECK(reg.get_components<component::position>()[player]->p.y + PLAYER_HEIGHT < PLATFORM_Y);
        CHECK(reg.get_components<component::velocity>()[player]->v.y < 0.F); // never blocked from below
        for (int tick = 0; tick < 200; ++tick) {        // comes back down and lands ON it
            reg.run_systems(DT);
        }
        CHECK(near(reg.get_components<component::position>()[player]->p.y + PLAYER_HEIGHT, PLATFORM_Y));
        CHECK(reg.get_components<component::grounded>()[player]->on_ground);
    }

    void test_drop_through_with_down()
    {
        registry reg;
        register_components(reg);
        register_physics_systems(reg);
        spawn_platform(reg);
        auto player = spawn_player(reg, vec2{50.F, PLATFORM_Y - PLAYER_HEIGHT}, 1.F);

        for (int tick = 0; tick < 5; ++tick) {          // standing on the platform
            reg.run_systems(DT);
        }
        CHECK(reg.get_components<component::grounded>()[player]->on_ground);
        reg.get_components<component::input_actions>()[player]->down = true;
        reg.run_systems(DT);
        reg.get_components<component::input_actions>()[player]->down = false;
        for (int tick = 0; tick < 60; ++tick) {         // 1 s: fell through and is NOT caught back
            reg.run_systems(DT);
        }
        CHECK(reg.get_components<component::position>()[player]->p.y > 320.F);
        CHECK(!reg.get_components<component::grounded>()[player]->on_ground);
        CHECK(near(reg.get_components<component::drop_through>()[player]->time_left, 0.F));
    }

    void test_down_in_the_air_does_nothing()
    {
        registry reg;
        register_components(reg);
        register_physics_systems(reg);
        spawn_platform(reg);
        auto player = spawn_player(reg, vec2{50.F, 100.F}, 1.F);

        reg.get_components<component::input_actions>()[player]->down = true;
        for (int tick = 0; tick < 20; ++tick) {          // still in the air (about 110 px of fall)
            reg.run_systems(DT);
        }
        CHECK(near(reg.get_components<component::drop_through>()[player]->time_left, 0.F));
        reg.get_components<component::input_actions>()[player]->down = false;
        for (int tick = 0; tick < 100; ++tick) {
            reg.run_systems(DT);
        }
        CHECK(near(reg.get_components<component::position>()[player]->p.y + PLAYER_HEIGHT, PLATFORM_Y)); // lands normally
    }
}

int main()
{
    test_knockback_decays_smoothly();
    test_running_is_still_instant();
    test_land_on_platform_from_above();
    test_pass_through_from_below();
    test_drop_through_with_down();
    test_down_in_the_air_does_nothing();
    std::cout << "knockback + platforms: OK\n";
    return 0;
}
