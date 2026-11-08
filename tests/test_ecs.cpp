#include <cstddef>
#include <iostream>
#include <stdexcept>
#include "../include/engine/ecs/registry.hpp"
#include "../include/engine/ecs/zipper_iterator.hpp"

static int failures = 0;
constexpr float FIRST_POSITION_X = 1.f;
constexpr float FIRST_POSITION_Y = 2.f;
constexpr float ZERO_POSITION_X = 0.f;
constexpr float ZERO_POSITION_Y = 0.f;
constexpr float FIRST_VELOCITY_X = 1.f;
constexpr float FIRST_VELOCITY_Y = 1.f;
constexpr int ENTITY_COUNT = 3;
constexpr int ENTITY_COUNT_SIX = 6;
constexpr float SYSTEM_DT = 0.016f;
constexpr float ZERO_DELTA = 0.f;
constexpr float CLONE_OFFSET_Y = 1.f;

#define CHECK(cond) \
    do { if (!(cond)) { std::cerr << "FAIL line " << __LINE__ << ": " #cond << std::endl; ++failures; } } while (0)

struct position { float x, y; };
struct velocity { float vx, vy; };

static auto count_positions(registry &registryData) -> int {
    int populatedSlots = 0;
    for (auto const &slot : registryData.get_components<position>())
        if (slot.has_value()) {
            ++populatedSlots;
        }
    return populatedSlots;
}

static void test_ids_are_recycled() {
    registry registryData;
    entity_t firstEntity = registryData.spawn_entity();
    std::size_t entityId = firstEntity;

    registryData.kill_entity(firstEntity);
    registryData.kill_entity(firstEntity);                       // second kill must do nothing
    entity_t secondEntity = registryData.spawn_entity();
    entity_t thirdEntity = registryData.spawn_entity();
    CHECK(std::size_t(secondEntity) == entityId);            // ID reused
    CHECK(std::size_t(thirdEntity) != std::size_t(secondEntity)); // never the same ID twice
}

static void test_add_component_with_lvalue() {
    registry registryData;
    registryData.register_component<position>();
    entity_t entityId = registryData.spawn_entity();
    position positionValue{.x=FIRST_POSITION_X, .y=FIRST_POSITION_Y};

    registryData.add_component(entityId, positionValue);                  // lvalue
    CHECK(registryData.get_components<position>()[entityId]->x == FIRST_POSITION_X);
}

static void test_unregistered_component_throws() {
    registry registryData;
    bool thrown = false;

    try { registryData.get_components<position>(); }
    catch (std::runtime_error const &) { thrown = true; }
    CHECK(thrown);
}

static void test_systems_run_every_tick() {
    registry registryData;
    registryData.register_component<position>();
    int updates = 0;
    int renders = 0;

    registryData.add_system<position>([&updates](registry &, sparse_array<position> &) { ++updates; });
    registryData.add_render_system<position>([&renders](registry &, sparse_array<position> &) { ++renders; });
    for (int loopIndex = 0; loopIndex < ENTITY_COUNT; ++loopIndex) {
        registryData.run_systems(SYSTEM_DT);
        registryData.run_render_systems(ZERO_DELTA);
    }
    CHECK(updates == ENTITY_COUNT);
    CHECK(renders == ENTITY_COUNT);
}

static void test_zipper_skips_incomplete_entities() {
    registry registryData;
    registryData.register_component<position>();
    registryData.register_component<velocity>();
    entity_t bothComponentsEntity = registryData.spawn_entity();
    entity_t onlyPositionEntity = registryData.spawn_entity();

    registryData.add_component(bothComponentsEntity, position{.x=ZERO_POSITION_X, .y=ZERO_POSITION_Y});
    registryData.add_component(bothComponentsEntity, velocity{.vx=FIRST_VELOCITY_X, .vy=FIRST_VELOCITY_Y});
    registryData.add_component(onlyPositionEntity, position{.x=ZERO_POSITION_X, .y=ZERO_POSITION_Y});

    int visits = 0;
    for (auto &&[positionValue, velocityValue] : zipper(registryData.get_components<position>(), registryData.get_components<velocity>())) {
        (void)positionValue; (void)velocityValue;
        ++visits;
    }
    CHECK(visits == 1);
}

static void test_kill_later_waits_for_apply() {
    registry registryData;
    registryData.register_component<position>();
    entity_t entityId = registryData.spawn_entity();

    registryData.add_component(entityId, position{.x=ZERO_POSITION_X, .y=ZERO_POSITION_Y});
    registryData.kill_entity_later(entityId);
    CHECK(registryData.is_alive(entityId));                   // nothing happened yet
    registryData.apply_commands();
    CHECK(!registryData.is_alive(entityId));
    CHECK(count_positions(registryData) == 0);
}

static void test_later_ignores_dead_entity() {
    registry registryData;
    registryData.register_component<position>();
    entity_t entityId = registryData.spawn_entity();

    registryData.add_component_later(entityId, position{.x=FIRST_POSITION_X, .y=FIRST_POSITION_Y});
    registryData.kill_entity(entityId);                       // killed before the command runs
    registryData.apply_commands();
    CHECK(count_positions(registryData) == 0);
}

static void test_spawn_inside_system() {
    registry registryData;
    registryData.register_component<position>();
    for (int entityIndex = 0; entityIndex < ENTITY_COUNT; ++entityIndex)
        registryData.add_component(registryData.spawn_entity(), position{.x=float(entityIndex), .y=ZERO_POSITION_Y});

    // for each entity visited, create a clone: must NOT touch the array being iterated
    registryData.add_system<position>([](registry &world, sparse_array<position> &positions) {
        for (auto &&[positionValue] : zipper(positions)) {
            entity_t cloneEntity = world.spawn_entity();
            world.add_component_later(cloneEntity, position{.x=positionValue.x, .y=positionValue.y + CLONE_OFFSET_Y});
        }
    });
    registryData.run_systems(SYSTEM_DT);
    CHECK(count_positions(registryData) == ENTITY_COUNT_SIX);         // 3 originals + 3 clones
}

int main() {
    test_ids_are_recycled();
    test_add_component_with_lvalue();
    test_unregistered_component_throws();
    test_systems_run_every_tick();
    test_zipper_skips_incomplete_entities();
    test_kill_later_waits_for_apply();
    test_later_ignores_dead_entity();
    test_spawn_inside_system();
    std::cout << (failures ? "SOME TESTS FAILED" : "all tests passed") << std::endl;
    return failures ? 1 : 0;
}
