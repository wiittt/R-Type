#include <cmath>
#include <cstdio>
#include "components/components.hpp"
#include "engine/ecs/systems.hpp"
#include "engine/physics/physics_config.hpp"
#include "game/game_systems.hpp"

static int failures = 0;

// Contrairement à assert, jamais désactivé en Release.
#define CHECK(cond) \
    do { if (!(cond)) { std::fprintf(stderr, "FAIL ligne %d : %s\n", __LINE__, #cond); ++failures; } } while (0)

static auto near(float leftValue, float rightValue, float epsilon) -> bool
{
    return std::abs(leftValue - rightValue) < epsilon;
}

namespace {
    constexpr float POSITION_START_X = 0.F;
    constexpr float POSITION_START_Y = 0.F;
    constexpr float POSITION_STEP = 60.F;
    constexpr float HALF_TICK_DT = 1.F / 60.F;
    constexpr float TICK_120_DT = 1.F / 120.F;
    constexpr float GRAVITY_SCALE_ZERO = 0.F;
    constexpr float GRAVITY_SCALE_ONE = 1.F;
    constexpr float GRAVITY_TICK_DT = 0.1F;
    constexpr float EXPECTED_FALL_DISTANCE = 1000.F;
    constexpr int POSITION_ITERATIONS = 60;
    constexpr int FALL_TICKS = 60;
    constexpr int FALL_TICKS_120 = 120;
    constexpr int PLAYER_INPUT_ITERATIONS = 60;
    constexpr float PLAYER_RIGHT_INPUT = 123.F;
    constexpr float PLAYER_DOWN_INPUT = -50.F;
}

// ---------------------------------------------------------------- position / gravité

static auto make_world() -> registry
{
    registry world;
    world.register_component<component::position>();
    world.register_component<component::velocity>();
    world.register_component<component::gravity_scale>();
    world.register_component<component::collider>();   // position_system saute les entités qui en ont un
    world.set_resource<physics_config>();               // gravity_system la lit
    return world;
}

static void test_position_60px_in_60_ticks()
{
    auto world = make_world();
    auto entityId = world.spawn_entity();

    world.add_component(entityId, component::position{{POSITION_START_X, POSITION_START_Y}});
    world.add_component(entityId, component::velocity{{POSITION_STEP, POSITION_START_Y}});
    world.add_system<component::position, component::velocity, component::collider>(position_system);
    for (int loopIndex = 0; loopIndex < POSITION_ITERATIONS; ++loopIndex) {
        world.run_systems(HALF_TICK_DT);
    }
    auto &position = world.get_components<component::position>()[entityId]->p;
    CHECK(near(position.x, POSITION_STEP, 0.01F));
    CHECK(position.y == POSITION_START_Y);
}

/* static void test_gravity_only_y_and_capped()
{
    auto r = make_world();
    auto e = r.spawn_entity();

    r.add_component(e, component::velocity{{5, 0}});
    r.add_component(e, component::gravity_scale{1.F});
    r.add_system<component::velocity, component::gravity_scale>(gravity_system);
    r.run_systems(0.5f);
    auto &v = r.get_components<component::velocity>()[e]->v;
    CHECK(v.x == 5.F);
    CHECK(near(v.y, 1000.F, 0.01f));
    for (int i = 0; i < 100; ++i)
        r.run_systems(0.5f);
    CHECK(v.y == component::MAX_FALL_SPEED);
} */

static void test_gravity_scale_zero_and_no_break()
{
    auto world = make_world();
    auto projectileEntity = world.spawn_entity();
    auto playerEntity = world.spawn_entity();

    world.add_component(projectileEntity, component::velocity{});
    world.add_component(projectileEntity, component::gravity_scale{GRAVITY_SCALE_ZERO});
    world.add_component(playerEntity, component::velocity{});
    world.add_component(playerEntity, component::gravity_scale{GRAVITY_SCALE_ONE});
    world.add_system<component::velocity, component::gravity_scale>(gravity_system);
    world.run_systems(GRAVITY_TICK_DT);
    auto &velocities = world.get_components<component::velocity>();
    CHECK(velocities[projectileEntity]->v.y == GRAVITY_SCALE_ZERO);
    CHECK(velocities[playerEntity]->v.y > GRAVITY_SCALE_ZERO);
}

// Distance parcourue en chute libre pendant 1 s, pour un pas de temps donné.
static auto fall_distance(float deltaTime, int ticks) -> float
{
    auto world = make_world();
    auto entityId = world.spawn_entity();

    world.add_component(entityId, component::position{{POSITION_START_X, POSITION_START_Y}});
    world.add_component(entityId, component::velocity{{POSITION_START_X, POSITION_START_Y}});
    world.add_component(entityId, component::gravity_scale{GRAVITY_SCALE_ONE});
    world.add_system<component::velocity, component::gravity_scale>(gravity_system);
    world.add_system<component::position, component::velocity, component::collider>(position_system);
    for (int loopIndex = 0; loopIndex < ticks; ++loopIndex) {
        world.run_systems(deltaTime);
    }
    return world.get_components<component::position>()[entityId]->p.y;
}

static void test_independent_of_tick_rate()
{
    const auto at60Ticks = fall_distance(HALF_TICK_DT, FALL_TICKS);
    const auto at120Ticks = fall_distance(TICK_120_DT, FALL_TICKS_120);

    CHECK(near(at60Ticks, at120Ticks, 10.F));     // ~1017 px contre ~1008 px (discrétisation)
    CHECK(near(at60Ticks, EXPECTED_FALL_DISTANCE, 20.F));    // théorie : g/2 * t² = 1000 px
}

// ---------------------------------------------------------------- input_system

static auto make_input_world() -> registry
{
    registry reg;
    reg.register_component<component::boost>();
    reg.register_component<component::eliminated>();   // input_system ignore les éliminés
    reg.register_component<component::input_actions>();
    reg.register_component<component::move_stats>();
    reg.register_component<component::state>();
    reg.register_component<component::grounded>();
    reg.register_component<component::velocity>();
    reg.add_system<component::input_actions, component::move_stats, component::state,
    component::grounded, component::velocity, component::boost>(input_system);
    return reg;
}

static auto spawn_player(registry &world, component::input_actions inputActions, bool onGround,
    component::player_state state = component::player_state::IDLE, vec2 velocity = {}) -> entity_t
{
    auto entityId = world.spawn_entity();
    component::state playerState;
    component::grounded groundedState;

    playerState.current = state;
    groundedState.on_ground = onGround;
    world.add_component(entityId, inputActions);
    world.add_component(entityId, component::move_stats{});
    world.add_component(entityId, playerState);
    world.add_component(entityId, groundedState);
    world.add_component(entityId, component::velocity{velocity});
    return entityId;
}

static void test_input_run_left_right()
{
    auto world = make_input_world();
    component::input_actions rightInput;
    component::input_actions leftInput;
    component::input_actions bothInputs;

    rightInput.right = true;
    leftInput.left = true;
    bothInputs.left = bothInputs.right = true;
    auto rightEntity = spawn_player(world, rightInput, true);
    auto leftEntity = spawn_player(world, leftInput, true);
    auto bothEntity = spawn_player(world, bothInputs, true);

    world.run_systems(HALF_TICK_DT);
    auto &velocities = world.get_components<component::velocity>();
    CHECK(velocities[rightEntity]->v.x == component::move_stats{}.run_speed);
    CHECK(velocities[leftEntity]->v.x == -component::move_stats{}.run_speed);
    CHECK(velocities[bothEntity]->v.x == POSITION_START_Y);        // gauche + droite s'annulent
}

static void test_input_jump_only_when_grounded()
{
    auto world = make_input_world();
    component::input_actions jumpInput;

    jumpInput.jump = true;
    auto inAirEntity = spawn_player(world, jumpInput, false);
    auto onGroundEntity = spawn_player(world, jumpInput, true);

    world.run_systems(HALF_TICK_DT);
    auto &velocities = world.get_components<component::velocity>();
    CHECK(velocities[inAirEntity]->v.y == POSITION_START_Y);
    CHECK(velocities[onGroundEntity]->v.y == -component::move_stats{}.jump_speed);
}

static void test_input_ignored_while_hit()
{
    auto world = make_input_world();
    component::input_actions inputActions;

    inputActions.right = true;
    inputActions.jump = true;
    auto entityId = spawn_player(world, inputActions, true, component::player_state::HIT, vec2{PLAYER_RIGHT_INPUT, PLAYER_DOWN_INPUT});

    world.run_systems(HALF_TICK_DT);
    auto &velocity = world.get_components<component::velocity>()[entityId]->v;
    // pas de contrôle en HIT : seul le frottement (drag) réduit la vitesse X, Y est intact
    CHECK(near(velocity.x, PLAYER_RIGHT_INPUT - (component::move_stats{}.drag * HALF_TICK_DT), 0.01F));
    CHECK(velocity.y == PLAYER_DOWN_INPUT);
}

static void test_input_stopped_while_attacking()
{
    auto world = make_input_world();
    component::input_actions inputActions;

    inputActions.right = true;
    inputActions.jump = true;
    auto attackEntity = spawn_player(world, inputActions, true, component::player_state::ATTACK, vec2{PLAYER_RIGHT_INPUT, 0.F});
    auto specialEntity = spawn_player(world, inputActions, true, component::player_state::SPECIAL_ATTACK, vec2{PLAYER_RIGHT_INPUT, 0.F});

    world.run_systems(HALF_TICK_DT);
    auto &velocities = world.get_components<component::velocity>();
    // pendant une attaque : sur place, même en courant ou en sautant (pas de glissade)
    for (auto entityId : {attackEntity, specialEntity}) {
        CHECK(velocities[entityId]->v.x == 0.F);
        CHECK(velocities[entityId]->v.y == 0.F);
    }
}

static void test_input_free_while_shooting_in_the_air()
{
    auto world = make_input_world();
    component::input_actions inputActions;

    inputActions.right = true;
    auto airEntity = spawn_player(world, inputActions, false, component::player_state::SPECIAL_ATTACK, vec2{PLAYER_RIGHT_INPUT, 0.F});
    auto groundEntity = spawn_player(world, inputActions, true, component::player_state::SPECIAL_ATTACK, vec2{PLAYER_RIGHT_INPUT, 0.F});

    world.run_systems(HALF_TICK_DT);
    auto &velocities = world.get_components<component::velocity>();
    // un tir en l'air ne bloque pas : le joueur garde le contrôle, au sol il reste sur place
    CHECK(velocities[airEntity]->v.x == component::move_stats{}.run_speed);
    CHECK(velocities[groundEntity]->v.x == 0.F);
}

int main()
{
    test_position_60px_in_60_ticks();
    //test_gravity_only_y_and_capped();
    test_gravity_scale_zero_and_no_break();
    test_independent_of_tick_rate();
    test_input_run_left_right();
    test_input_jump_only_when_grounded();
    test_input_ignored_while_hit();
    test_input_stopped_while_attacking();
    test_input_free_while_shooting_in_the_air();
    std::puts((failures != 0) ? "DES TESTS ECHOUENT" : "tous les tests passent");
    return (failures != 0) ? 1 : 0;
}
