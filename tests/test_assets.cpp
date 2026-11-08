/*
** EPITECH PROJECT, 2026
** test_assets
** File description:
** asset table and "assets" config section
*/

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include "engine/config/config_loader.hpp"

namespace {
    int failures = 0;
    constexpr int UNKNOWN_LOOKUP_ID = 5;
    constexpr int BABABOY_ID = 1;
    constexpr int ROCK_ID = 7;
    constexpr int INVALID_ID = 2;
    constexpr std::size_t EXPECTED_TEXTURE_COUNT = 2U;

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
    engine::asset_table empty;
    check(empty.id_of("x") == engine::PLACEHOLDER_ASSET_ID && empty.find(UNKNOWN_LOOKUP_ID) == nullptr, "empty table: unknown => placeholder / nullptr");

    auto cfg = config_loader::parse_config(R"({"assets": {"textures": [
        {"name": "bababoy", "id": 1, "path": "assets/sprites/bababoy.png"},
        {"name": "rock", "id": 7, "path": "assets/sprites/rock.png"}]}})");
    auto const &table = cfg.assets;
    check(table.entries().size() == EXPECTED_TEXTURE_COUNT, "two entries");
    check(table.id_of("rock") == ROCK_ID && table.id_of("bababoy") == BABABOY_ID, "id_of");
    check(table.id_of("ghost") == engine::PLACEHOLDER_ASSET_ID, "unknown name => 0");
    check(table.find(ROCK_ID) != nullptr && table.find(ROCK_ID)->path == "assets/sprites/rock.png", "find by id");
    check(table.find(INVALID_ID) == nullptr, "unknown id => nullptr");

    check(config_loader::parse_config(R"({"assets": {}})").assets.entries().empty(), "no textures: empty table");
    check(rejects(R"({"assets": {"sounds": []}})"), "unknown field");
    check(rejects(R"({"assets": {"textures": {}}})"), "textures not an array");
    check(rejects(R"({"assets": {"textures": [{"name": "a", "id": 1}]}})"), "missing path");
    check(rejects(R"({"assets": {"textures": [{"name": "a", "id": 0, "path": "p"}]}})"), "id 0 reserved");
    check(rejects(R"({"assets": {"textures": [{"name": "a", "id": -1, "path": "p"}]}})"), "negative id");
    check(rejects(R"({"assets": {"textures": [{"name": "a", "id": "1", "path": "p"}]}})"), "id not a number");
    check(rejects(R"({"assets": {"textures": [{"name": "a", "id": 1, "path": "p"}, {"name": "a", "id": 2, "path": "q"}]}})"), "duplicate name");
    check(rejects(R"({"assets": {"textures": [{"name": "a", "id": 1, "path": "p"}, {"name": "b", "id": 1, "path": "q"}]}})"), "duplicate id");
    check(rejects(R"({"assets": {"textures": [{"name": "", "id": 1, "path": "p"}]}})"), "empty name");

    if (failures == 0) {
        std::cout << "test_assets: all passed\n";
    }
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
