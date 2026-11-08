/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** World
*/

#pragma once

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <cstdint>
#include <map>
#include <unordered_map>
#include <vector>
#include "client/CharacterSelect.hpp"
#include "client/Hud.hpp"
#include "client/client.hpp"
#include "engine/ecs/registry.hpp"
#include "engine/math/vec2.hpp"
#include "engine/render/render_components.hpp"

// the server sends 60 snapshots per second
inline constexpr float SNAPSHOT_INTERVAL = 1.f / 60.f;

// moving more than that in one snapshot is a teleport, so no smoothing
inline constexpr float TELEPORT_DISTANCE = 150.f;

// animation texture ids start after the ids of the asset table
inline constexpr std::uint32_t SKIN_TEXTURE_BASE = 1000;
inline constexpr std::uint32_t TEXTURES_PER_SKIN = 16;
inline constexpr std::uint32_t FALL_TEXTURE = TEXTURES_PER_SKIN - 1;  // after the state ones

// going down more than that in the air means falling, in px
inline constexpr float FALL_THRESHOLD = 1.f;

// the smallest layer is drawn first
inline constexpr int LAYER_PLATFORM = 1;
inline constexpr int LAYER_ROCK = 2;
inline constexpr int LAYER_ITEM = 3;
inline constexpr int LAYER_PROJECTILE = 4;
inline constexpr int LAYER_PLAYER = 5;

inline constexpr float EXPLOSION_TIME = 0.35f;  // seconds
inline constexpr float DEFAULT_EXPLOSION_RADIUS = 120.f;

// copy of the server entities in an engine registry, drawn with the engine draw list
class World {
public:
    World();

    // id is the one of the asset table
    void setRockTexture(std::uint32_t id, const sf::Texture &texture);

    // kind is the index of the item in config/items.json
    void setItemTexture(uint8_t kind, std::uint32_t id, const sf::Texture &texture);

    void setBombTexture(std::uint32_t id, const sf::Texture &texture);
    void setExplosionRadius(float radius);

    // create, move or remove entities like on the server
    void applySnapshot(const Snapshot &snapshot, const SkinSprites &skins, uint8_t mySlot, std::size_t mySkin);

    void draw(sf::RenderWindow &window, const Hud &hud, const SkinSprites &skins, uint8_t mySlot, bool colorblind);

private:
    // a server entity and its entity in the registry
    struct Tracked {
        std::size_t entity = 0;
        EntityInfo info;
        std::size_t skin = 0;
        vec2 previousHitbox;
        bool smooth = false;   // false right after a spawn or a teleport
        bool falling = false;  // in the air and going down
    };

    std::size_t skinOf(const EntityInfo &info, const std::unordered_map<uint8_t, std::size_t> &skins,
        uint8_t mySlot, std::size_t mySkin) const;
    vec2 drawPosition(const EntityInfo &info, const SkinSprites &skins, std::size_t skin, bool falling) const;
    void fillSprite(const Tracked &tracked, const SkinSprites &skins, bool colorblind);
    void drawItems(sf::RenderWindow &window);
    void drawNames(sf::RenderWindow &window, const Hud &hud, uint8_t mySlot, bool colorblind) const;
    float alpha() const;
    bool fillTexture(component::sprite &sprite, std::uint32_t id, const EntityInfo &info, int layer);
    void drawExplosions(sf::RenderWindow &window);

    struct Explosion {
        sf::Vector2f center;
        sf::Clock clock;
    };

    registry _registry;
    std::unordered_map<std::uint32_t, Tracked> _entities; // by server id
    std::map<std::uint32_t, const sf::Texture *> _textures; // by texture_id
    sf::Texture _placeholder; // white pixel for the rectangles
    std::uint32_t _rockTexture = 0; // 0 means rectangles
    std::unordered_map<uint8_t, std::uint32_t> _itemTextures; // texture_id by item kind
    std::uint32_t _bombTexture = 0; // 0 means rectangles
    float _explosionRadius = DEFAULT_EXPLOSION_RADIUS;
    std::vector<Explosion> _explosions;
    sf::Clock _sinceSnapshot;
};