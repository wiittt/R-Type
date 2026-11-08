#include <cmath>
#include <iostream>

#include "components/components.hpp"
#include "engine/ecs/registry.hpp"
#include "engine/ecs/systems.hpp"
#include "engine/render/draw_list.hpp"
#include "engine/math/vec2.hpp"

static int failures = 0;
constexpr float BASE_X = 100.F;
constexpr float BASE_Y = 200.F;
constexpr float ZERO_X = 0.F;
constexpr float ZERO_Y = 0.F;
constexpr float HALF_X = 50.F;
constexpr float INTERP_X = 42.F;
constexpr float INTERP_Y = 84.F;
constexpr float HIDDEN_X = 999.F;
constexpr float HIDDEN_Y = 999.F;
constexpr float DEAD_X = 123.F;
constexpr float DEAD_Y = 456.F;
constexpr float VISIBLE_X = 10.F;
constexpr float VISIBLE_Y = 10.F;
constexpr float LAYER_VISIBLE = 0;
constexpr float LAYER_FRONT = 1;
constexpr float LAYER_BACK = 2;
constexpr float LAYER_TEST = 3;
constexpr float ALPHA_START = 0.F;
constexpr float ALPHA_HALF = 0.5F;
constexpr float ALPHA_FULL = 1.F;
constexpr float ALPHA_INTERP = 0.75F;
constexpr float LOW_X = 1.F;
constexpr float LOW_Y = 1.F;
constexpr float HIGH_X = 2.F;
constexpr float HIGH_Y = 2.F;
constexpr float SAME_X = 3.F;
constexpr float SAME_Y = 3.F;
constexpr float UPDATED_X = 30.F;
constexpr float UPDATED_Y = 40.F;
constexpr std::size_t SINGLE_ITEM_COUNT = 1U;
constexpr std::size_t THREE_ITEMS_COUNT = 3U;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            std::cerr << "FAIL line " << __LINE__ << ": " #cond << '\n'; \
            ++failures; \
        } \
    } while (0)

static void test_one_entity_builds_one_draw_item() {
    registry reg;
    reg.register_component<component::position>();
    reg.register_component<component::sprite>();
    reg.register_component<component::previous_position>();

    auto entity = reg.spawn_entity();
    reg.add_component(entity, component::position{vec2{BASE_X, BASE_Y}});
    reg.add_component(entity, component::sprite{.layer = static_cast<int>(LAYER_FRONT), .visible = true});
    reg.add_component(entity, component::previous_position{vec2{ZERO_X, ZERO_Y}, true});

    auto draw_items = build_draw_list(reg, ALPHA_FULL);

    CHECK((draw_items.size() == SINGLE_ITEM_COUNT));
    CHECK((draw_items[0].position == vec2{BASE_X, BASE_Y}));
}

static void test_alpha_interpolates_previous_position() {
    registry reg;
    reg.register_component<component::position>();
    reg.register_component<component::sprite>();
    reg.register_component<component::previous_position>();

    auto entity = reg.spawn_entity();
    reg.add_component(entity, component::position{vec2{BASE_X, ZERO_Y}});
    reg.add_component(entity, component::sprite{.layer = static_cast<int>(LAYER_VISIBLE), .visible = true});
    reg.add_component(entity, component::previous_position{vec2{ZERO_X, ZERO_Y}, true});

    auto items0 = build_draw_list(reg, ALPHA_START);
    auto items05 = build_draw_list(reg, ALPHA_HALF);
    auto items1 = build_draw_list(reg, ALPHA_FULL);

    CHECK((items0.size() == SINGLE_ITEM_COUNT));
    CHECK((items05.size() == SINGLE_ITEM_COUNT));
    CHECK((items1.size() == SINGLE_ITEM_COUNT));
    CHECK((items0[0].position.x == ZERO_X));
    CHECK((items05[0].position.x == HALF_X));
    CHECK((items1[0].position.x == BASE_X));
}

static void test_without_previous_position_uses_raw_position() {
    registry reg;
    reg.register_component<component::position>();
    reg.register_component<component::sprite>();
    reg.register_component<component::previous_position>();

    auto entity = reg.spawn_entity();
    reg.add_component(entity, component::position{vec2{INTERP_X, INTERP_Y}});
    reg.add_component(entity, component::sprite{.layer = static_cast<int>(LAYER_TEST), .visible = true});

    auto items = build_draw_list(reg, ALPHA_INTERP);

    CHECK((items.size() == SINGLE_ITEM_COUNT));
    CHECK((items[0].position == vec2{INTERP_X, INTERP_Y}));
}

static void test_exclusions_skip_invisible_and_dead_entities() {
    registry reg;
    reg.register_component<component::position>();
    reg.register_component<component::sprite>();
    reg.register_component<component::previous_position>();

    auto visible = reg.spawn_entity();
    auto hidden = reg.spawn_entity();
    auto dead = reg.spawn_entity();

    reg.add_component(visible, component::position{vec2{VISIBLE_X, VISIBLE_Y}});
    reg.add_component(visible, component::sprite{.layer = static_cast<int>(LAYER_VISIBLE), .visible = true});
    reg.add_component(hidden, component::position{vec2{HIDDEN_X, HIDDEN_Y}});
    reg.add_component(hidden, component::sprite{.layer = static_cast<int>(LAYER_VISIBLE), .visible = false});
    reg.add_component(dead, component::position{vec2{DEAD_X, DEAD_Y}});
    reg.add_component(dead, component::sprite{.layer = static_cast<int>(LAYER_VISIBLE), .visible = true});
    reg.add_component(dead, component::previous_position{.p=vec2{ZERO_X, ZERO_Y}, .initialized=true});

    reg.kill_entity_later(dead);
    reg.apply_commands();

    auto items = build_draw_list(reg, ALPHA_FULL);

    CHECK((items.size() == SINGLE_ITEM_COUNT));
    CHECK((items[0].position == vec2{VISIBLE_X, VISIBLE_Y}));
}

static void test_draw_list_is_sorted_by_layer_stably() {
    registry reg;
    reg.register_component<component::position>();
    reg.register_component<component::sprite>();
    reg.register_component<component::previous_position>();

    auto low = reg.spawn_entity();
    auto high = reg.spawn_entity();
    auto same = reg.spawn_entity();

    reg.add_component(low, component::position{vec2{LOW_X, LOW_Y}});
    reg.add_component(low, component::sprite{.layer = static_cast<int>(LAYER_BACK), .visible = true});
    reg.add_component(high, component::position{vec2{HIGH_X, HIGH_Y}});
    reg.add_component(high, component::sprite{.layer = static_cast<int>(LAYER_FRONT), .visible = true});
    reg.add_component(same, component::position{vec2{SAME_X, SAME_Y}});
    reg.add_component(same, component::sprite{.layer = static_cast<int>(LAYER_FRONT), .visible = true});

    auto items = build_draw_list(reg, ALPHA_FULL);

    CHECK((items.size() == THREE_ITEMS_COUNT));
    CHECK((items[0].sprite.layer == static_cast<int>(LAYER_FRONT)));
    CHECK((items[1].sprite.layer == static_cast<int>(LAYER_FRONT)));
    CHECK((items[2].sprite.layer == static_cast<int>(LAYER_BACK)));
    CHECK((items[0].position == vec2{HIGH_X, HIGH_Y}));
    CHECK((items[1].position == vec2{SAME_X, SAME_Y}));
}

static void test_snapshot_system_updates_previous_position() {
    registry reg;
    reg.register_component<component::position>();
    reg.register_component<component::previous_position>();

    auto entity = reg.spawn_entity();
    reg.add_component(entity, component::position{vec2{VISIBLE_X, 20.F}});
    reg.add_component(entity, component::previous_position{.p=vec2{ZERO_X, ZERO_Y}, .initialized=true});

    snapshot_system(reg,
        reg.get_components<component::position>(),
        reg.get_components<component::previous_position>());

    CHECK((reg.get_components<component::previous_position>()[entity]->p == vec2{VISIBLE_X, 20.F}));

    reg.get_components<component::position>()[entity]->p = vec2{UPDATED_X, UPDATED_Y};
    snapshot_system(reg,
        reg.get_components<component::position>(),
        reg.get_components<component::previous_position>());

    CHECK((reg.get_components<component::previous_position>()[entity]->p == vec2{UPDATED_X, UPDATED_Y}));
}

int main() {
    test_one_entity_builds_one_draw_item();
    test_alpha_interpolates_previous_position();
    test_without_previous_position_uses_raw_position();
    test_exclusions_skip_invisible_and_dead_entities();
    test_draw_list_is_sorted_by_layer_stably();
    test_snapshot_system_updates_previous_position();

    std::cout << ((failures != 0) ? "SOME TESTS FAILED" : "all renderer tests passed") << '\n';
    return (failures != 0) ? 1 : 0;
}
