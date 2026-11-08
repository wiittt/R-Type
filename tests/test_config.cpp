/*
** EPITECH PROJECT, 2026
** test_config
** File description:
** unit tests for config parsing and validation
*/

#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <string>

#include "engine/config/config_loader.hpp"
#include "engine/physics/physics_config.hpp"

static int failures = 0;
constexpr auto EPSILON = 1e-6F;
constexpr auto TEST_VAL = 1000.0F;
constexpr auto TEST_FALL = 1500.0F;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            std::cerr << "FAIL line " << __LINE__ << ": " << #cond << '\n'; \
            ++failures; \
        } \
    } while (0)

static auto expect_exception(std::string const &label, const std::function<void()> &func,
    std::string const &needle = "") -> void
{
    try {
        func();
        std::cerr << "FAIL: " << label << " did not throw" << '\n';
        ++failures;
    } catch (std::exception const &e) {
        if (!needle.empty()) {
            std::string const message = e.what();
            if (message.find(needle) == std::string::npos) {
                std::cerr << "FAIL: " << label << " message did not contain '" << needle << "': " << message << '\n';
                ++failures;
            }
        }
    }
}

static void expect_parse_error(std::string const &label, std::string const &text, std::string const &needle)
{
    expect_exception(label, [&text] { (void)config_loader::parse_config(text); }, needle);
}

static void test_default_physics_values()
{
    auto cfg = config_loader::parse_config("{}");

    CHECK(std::fabs(cfg.physics.gravity - GRAVITY) < EPSILON);
    CHECK(std::fabs(cfg.physics.max_fall_speed - MAX_FALL_SPEED) < EPSILON);
}

static void test_gravity_override_keeps_default_fall_speed()
{
    auto cfg = config_loader::parse_config(R"({"physics": {"gravity": 1000}})");

    CHECK(std::fabs(cfg.physics.gravity - TEST_VAL) < EPSILON);
    CHECK(std::fabs(cfg.physics.max_fall_speed - MAX_FALL_SPEED) < EPSILON);
}

static void test_both_values_override()
{
    auto cfg = config_loader::parse_config(R"({"physics": {"gravity": 1000, "max_fall_speed": 1500}})");

    CHECK(std::fabs(cfg.physics.gravity - TEST_VAL) < EPSILON);
    CHECK(std::fabs(cfg.physics.max_fall_speed - TEST_FALL) < EPSILON);
}

static void test_invalid_values_throw()
{
    expect_parse_error("gravity type", R"({"physics": {"gravity": "abc"}})", "gravity");
    expect_parse_error("negative gravity", R"({"physics": {"gravity": -5}})", "gravity");
    expect_parse_error("zero max_fall_speed", R"({"physics": {"max_fall_speed": 0}})", "max_fall_speed");
    expect_parse_error("gravity overflow", R"({"physics": {"gravity": 1e300}})", "gravity");
}

static void test_unknown_names_throw()
{
    expect_parse_error("unknown field", R"({"physics": {"gravty": 1}})", "gravty");
    expect_parse_error("unknown section", R"({"window": {}})", "window");
    expect_parse_error("flat format is not accepted", R"({"gravity": 1000})", "gravity");
}

static void test_wrong_shapes_throw()
{
    expect_parse_error("physics not an object", R"({"physics": 5})", "object");
    expect_parse_error("root not an object", "[]", "object");
    expect_parse_error("malformed json", R"({"physics": )", "Failed to parse config");
}

static void test_missing_file_throws_with_path()
{
    auto path = std::filesystem::path("nonexistent_config/engine_missing.json");

    expect_exception("missing file", [path] {
        (void)config_loader::load_config(path.string());
    }, path.string());
}

static void test_load_config_from_file()
{
    auto path = std::filesystem::temp_directory_path() / "test_engine_config.json";

    {
        std::ofstream out(path);
        out << R"({"physics": {"gravity": 1000}})";
    }
    auto cfg = config_loader::load_config(path.string());
    std::filesystem::remove(path);
    CHECK(std::fabs(cfg.physics.gravity - TEST_VAL) < EPSILON);
}

auto main() -> int
{
    test_default_physics_values();
    test_gravity_override_keeps_default_fall_speed();
    test_both_values_override();
    test_invalid_values_throw();
    test_unknown_names_throw();
    test_wrong_shapes_throw();
    test_missing_file_throws_with_path();
    test_load_config_from_file();

    std::cout << ((failures != 0) ? "SOME TESTS FAILED" : "all config tests passed") << '\n';
    return (failures != 0) ? 1 : 0;
}
