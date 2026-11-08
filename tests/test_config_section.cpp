/*
** EPITECH PROJECT, 2026
** test_config_sections
** File description:
** camera and input_bindings sections of the config
*/

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include "engine/config/config_loader.hpp"

namespace {
    int failures = 0;
    constexpr float DEFAULT_CAMERA_MIN_WIDTH = 800.F;
    constexpr float DEFAULT_CAMERA_MAX_WIDTH = 3200.F;
    constexpr float CAMERA_MARGIN = 200.F;
    constexpr float CAMERA_FOLLOW_SPEED = 3.5F;
    constexpr std::size_t EXPECTED_BINDING_COUNT = 2U;

    void check(bool is_ok, char const *what) {
        if (!is_ok) { std::cerr << "FAIL: " << what << "\n"; ++failures; }
    }
    auto rejects(char const *text) -> bool {
        try { (void)config_loader::parse_config(text); } catch (std::runtime_error const &) { return true; }
        return false;
    }
}

auto main() -> int
{
    auto none = config_loader::parse_config("{}");
    check(none.camera.min_width == DEFAULT_CAMERA_MIN_WIDTH && none.camera.max_width == DEFAULT_CAMERA_MAX_WIDTH, "defaults: camera");
    check(none.input_bindings.keys.empty(), "defaults: no bindings");

    auto cam = config_loader::parse_config(R"({"camera": {"margin": 200, "follow_speed": 3.5}})");
    check(cam.camera.margin == CAMERA_MARGIN && cam.camera.follow_speed == CAMERA_FOLLOW_SPEED, "camera: override");
    check(cam.camera.max_width == DEFAULT_CAMERA_MAX_WIDTH, "camera: absent key keeps default");

    check(rejects(R"({"camera": {"zoom": 1}})"), "camera: unknown field");
    check(rejects(R"({"camera": {"margin": -1}})"), "camera: margin < 0");
    check(rejects(R"({"camera": {"min_width": 2000, "max_width": 1000}})"), "camera: max < min");
    check(rejects(R"({"camera": {"aspect": 0}})"), "camera: aspect 0");
    check(rejects(R"({"camera": {"follow_speed": "fast"}})"), "camera: wrong type");
    check(rejects(R"({"camera": []})"), "camera: not an object");

    auto in = config_loader::parse_config(R"({"input_bindings": {"left": "Q", "jump": "Space"}})");
    check(in.input_bindings.keys.size() == EXPECTED_BINDING_COUNT && in.input_bindings.keys.at("left") == "Q", "bindings: read");
    check(rejects(R"({"input_bindings": {"fly": "F"}})"), "bindings: unknown action");
    check(rejects(R"({"input_bindings": {"left": 3}})"), "bindings: not a string");
    check(rejects(R"({"input_bindings": {"left": ""}})"), "bindings: empty key");

    check(rejects(R"({"audio": {}})"), "unknown section still rejected");
    check(rejects(R"({"physics": {"gravity": -1}})"), "physics: still validated");

    if (failures == 0) {
        std::cout << "test_config_sections: all passed\n";
    }
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
