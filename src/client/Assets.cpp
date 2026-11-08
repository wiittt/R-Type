/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Assets
*/

#include "client/Assets.hpp"
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include "game/items_config.hpp"

// the config of the game, the default one if the file is missing or broken
// read config/engine.json, default values if it fails
engine_config loadConfig()
{
    try {
        return config_loader::load_config(CONFIG_PATH);
    } catch (const std::exception &error) {
        std::cerr << error.what() << ", default config used" << std::endl;
    }
    return engine_config{};
}

void loadSkins(SkinSprites &skins, const engine::asset_table &assets)
{
    for (std::size_t i = 0; i < SKIN_COUNT; i++) {
        const engine::asset_entry *entry = assets.find(assets.id_of(SKINS[i].asset));

        if (entry == nullptr) {
            std::cerr << "No asset " << SKINS[i].asset << " in " << CONFIG_PATH << ", rectangles are used" << std::endl;
            continue;
        }
        if (!skins[i].load(entry->path))
            std::cerr << "No sprites found in " << entry->path << ", rectangles are used" << std::endl;
    }
}

std::optional<sf::Texture> loadTexture(const engine::asset_table &assets, const std::string &name,
    const std::string &fallback)
{
    const engine::asset_entry *entry = assets.find(assets.id_of(name));
    sf::Texture texture;

    if (entry == nullptr) {
        std::cerr << "No asset " << name << " in " << CONFIG_PATH << ", " << fallback << std::endl;
        return std::nullopt;
    }
    // a missing file is checked first, so SFML prints no error
    if (!std::filesystem::exists(entry->path) || !texture.loadFromFile(entry->path)) {
        std::cerr << "Cannot load " << entry->path << ", " << fallback << std::endl;
        return std::nullopt;
    }
    return texture;
}

// load the texture of each item, the bomb one is also used for thrown bombs
static items_config loadItems()
{
    try {
        return items_loader::load_items(ITEMS_PATH);
    } catch (const std::exception &error) {
        std::cerr << error.what() << ", items are drawn as rectangles" << std::endl;
    }
    return items_config{};
}

// load the texture of each item, the bomb one is also used for thrown bombs
static void loadItemTextures(ArenaTextures &textures, World &world, const engine::asset_table &assets)
{
    items_config items = loadItems();

    textures.items.resize(items.items.size());
    for (std::size_t kind = 0; kind < items.items.size(); kind++) {
        const item_definition &item = items.items[kind];
        std::uint32_t id = assets.id_of(item.texture);

        if (item.effect == component::item_effect::BOMB)
            world.setExplosionRadius(item.bomb.radius);
        if (item.texture.empty())
            continue;
        textures.items[kind] = loadTexture(assets, item.texture, "this item is drawn as a rectangle");
        if (!textures.items[kind])
            continue;
        world.setItemTexture(static_cast<uint8_t>(kind), id, *textures.items[kind]);
        if (item.effect == component::item_effect::BOMB)
            world.setBombTexture(id, *textures.items[kind]);
    }
}

void loadArena(ArenaTextures &textures, World &world, const engine::asset_table &assets)
{
    textures.rock = loadTexture(assets, "rock", "rocks are drawn as rectangles");
    if (textures.rock)
        world.setRockTexture(assets.id_of("rock"), *textures.rock);
    loadItemTextures(textures, world, assets);
}