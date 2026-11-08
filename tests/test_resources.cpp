/*
** EPITECH PROJECT, 2026
** test_resource
** File description:
** check the resource behavior
*/

#include "engine/ecs/resources.hpp"
#include "../include/engine/ecs/registry.hpp"
#include <iostream>

constexpr int TEST_NB = 42;
constexpr int INITIAL_RESOURCE = 0;
constexpr int RESOURCE_INCREMENT = 1;
constexpr int REPLACEMENT_VALUE = 5;
constexpr int UPDATED_VALUE = 7;
constexpr int MUTATED_VALUE = 10;
constexpr int MUTATION_RESULT = 11;
constexpr int NON_COPYABLE_VALUE = 7;
constexpr int SYSTEM_RUNS = 3;

struct non_copyable {
    int value;

    explicit non_copyable(int val) : value(val) {}
    non_copyable(non_copyable const &) = delete;
    auto operator=(non_copyable const &) -> non_copyable & = delete;
    non_copyable(non_copyable &&) = default;
    auto operator=(non_copyable &&) -> non_copyable & = default;
};

struct tracked_resource {
    static inline int destructor_calls = 0;

    int value;

    explicit tracked_resource(int val = 0) : value(val) {}
    ~tracked_resource() {
        ++destructor_calls;
    }
};

auto expect_true(bool cond, std::string const &message) -> void {
    if (!cond) {
        throw std::runtime_error(message);
    }
}

auto test_set_and_get_int() -> void {
    resources res;

    res.set_resource<int>(TEST_NB);
    expect_true(res.get_resource<int>() == TEST_NB, "set_resource/get_resource<int> did not store TEST_NB");
}

auto test_missing_resource_throws_out_of_range() -> void {
    resources res;
    bool threw = false;

    try {
        (void)res.get_resource<int>();
    } catch (const std::out_of_range &) {
        threw = true;
    }
    expect_true(threw, "get_resource on a missing resource should throw std::out_of_range");
}

auto test_has_and_remove_resource() -> void {
    resources res;

    expect_true(!res.has_resource<int>(), "has_resource<int> should be false before insertion");
    res.set_resource<int>(TEST_NB);
    expect_true(res.has_resource<int>(), "has_resource<int> should be true after insertion");
    res.remove_resource<int>();
    expect_true(!res.has_resource<int>(), "has_resource<int> should be false after remove_resource");
}

auto test_replace_resource() -> void {
    resources res;

    res.set_resource<int>(REPLACEMENT_VALUE);
    res.set_resource<int>(UPDATED_VALUE);
    expect_true(res.get_resource<int>() == UPDATED_VALUE, "second set_resource<int> should replace the stored value");
}

auto test_mutating_reference_updates_storage() -> void {
    resources res;

    res.set_resource<int>(MUTATED_VALUE);
    res.get_resource<int>() += RESOURCE_INCREMENT;
    expect_true(res.get_resource<int>() == MUTATION_RESULT, "get_resource<int>() += 1 should mutate the stored value");
}

auto test_non_copyable_type_can_be_stored() -> void {
    resources res;

    res.set_resource<non_copyable>(NON_COPYABLE_VALUE);
    expect_true(res.get_resource<non_copyable>().value == NON_COPYABLE_VALUE, "non-copyable Resource should be stored successfully");
}

auto test_system_without_components_reads_and_updates_resource() -> void {
    registry reg;

    reg.set_resource<int>(INITIAL_RESOURCE);
    reg.add_system<>([](registry &inner_reg) {
        inner_reg.get_resource<int>() += RESOURCE_INCREMENT;
    });
    for (int i = 0; i < SYSTEM_RUNS; ++i) {
        reg.run_systems(0.016F);
    }
    expect_true(reg.get_resource<int>() == SYSTEM_RUNS, "system without components should increment the resource counter three times");
}

auto test_resource_destructor_called_once() -> void {
    tracked_resource::destructor_calls = 0;
    {
        registry reg;

        reg.set_resource<tracked_resource>(TEST_NB);
        reg.add_system<>([](registry &inner_reg) {
            ++inner_reg.get_resource<tracked_resource>().value;
        });
        reg.run_systems(0.016F);
    }
    expect_true(tracked_resource::destructor_calls == 1, "resource destructor should be called exactly once when the registry is destroyed");
}

auto test_resource() -> void {
    resources res;
    res.set_resource<int>(TEST_NB);
    res.set_resource<std::string>("Hello, World!");

    int &intRes = res.get_resource<int>();
    auto &strRes = res.get_resource<std::string>();

    expect_true(intRes == TEST_NB, "Failed to get int resource");
    expect_true(strRes == "Hello, World!", "Failed to get string resource");

    expect_true(res.has_resource<int>(), "has_resource failed for int");
    expect_true(res.has_resource<std::string>(), "has_resource failed for string");

    res.remove_resource<int>();
    expect_true(!res.has_resource<int>(), "remove_resource failed for int");
}

auto main() -> int {
    try {
        test_set_and_get_int();
        test_missing_resource_throws_out_of_range();
        test_has_and_remove_resource();
        test_replace_resource();
        test_mutating_reference_updates_storage();
        test_non_copyable_type_can_be_stored();
        test_system_without_components_reads_and_updates_resource();
        test_resource_destructor_called_once();
        test_resource();
        std::cout << "All resource tests passed!" << '\n';
    } catch (const std::exception &e) {
        std::cerr << "Resource test failed: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
