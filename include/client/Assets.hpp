/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Assets
*/

#pragma once

#include <SFML/Graphics.hpp>
#include <optional>
#include <string>
#include <vector>
#include "client/CharacterSelect.hpp"
#include "client/World.hpp"
#include "engine/config/config_loader.hpp"

// shared with the server, paths from the root of the repository
inline constexpr const char *CONFIG_PATH = "config/engine.json";
inline constexpr const char *ITEMS_PATH = "config/items.json";

// must live as long as the world, which only keeps pointers to them
struct ArenaTextures {
    std::optional<sf::Texture> rock;
    std::vector<std::optional<sf::Texture>> items;  // same index as config/items.json
};

// read config/engine.json, default values if it fails
engine_config loadConfig();

// a missing skin is drawn as a rectangle
void loadSkins(SkinSprites &skins, const engine::asset_table &assets);

// one texture of the asset table, nothing if it is missing
// fallback is what happens without it, printed in the error message
std::optional<sf::Texture> loadTexture(const engine::asset_table &assets, const std::string &name,
    const std::string &fallback);

// load the rock, item and bomb textures and give them to the world
void loadArena(ArenaTextures &textures, World &world, const engine::asset_table &assets);