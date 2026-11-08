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

// time between two snapshots of the server (60 per second)
inline constexpr float SNAPSHOT_INTERVAL = 1.f / 60.f;

// an entity that moved more than that between two snapshots teleported (respawn): no smoothing
inline constexpr float TELEPORT_DISTANCE = 150.f;

// texture ids of the animations, after the ids of the asset table
inline constexpr std::uint32_t SKIN_TEXTURE_BASE = 1000;
inline constexpr std::uint32_t TEXTURES_PER_SKIN = 16;
inline constexpr std::uint32_t FALL_TEXTURE = TEXTURES_PER_SKIN - 1; // after the ones of the states

// fall: a character in the air that went down more than that since the last snapshot is falling, in px
inline constexpr float FALL_THRESHOLD = 1.f;

// drawing order of the engine draw list, the smallest first
inline constexpr int LAYER_PLATFORM = 1;
inline constexpr int LAYER_ROCK = 2;
inline constexpr int LAYER_ITEM = 3;
inline constexpr int LAYER_PROJECTILE = 4;
inline constexpr int LAYER_PLAYER = 5;

// bombs: the explosion drawn where a bomb disappeared
inline constexpr float EXPLOSION_TIME = 0.35f;  // s
inline constexpr float DEFAULT_EXPLOSION_RADIUS = 120.f;

// the game world of the client, kept in an ECS registry of the engine
// every snapshot updates the entities, then the engine draw list says what to draw, where and in which order,
// with positions smoothed between two snapshots (interpolation)
class World {
public:
    World();

    // rocks: the texture to use, with its id in the asset table
    void setRockTexture(std::uint32_t id, const sf::Texture &texture);

    // items: the texture of one item of config/items.json (kind: its index in the file)
    void setItemTexture(uint8_t kind, std::uint32_t id, const sf::Texture &texture);

    // bombs: the texture of a thrown bomb, and the radius of its explosion from config/items.json
    void setBombTexture(std::uint32_t id, const sf::Texture &texture);
    void setExplosionRadius(float radius);

    // a new snapshot: entities created, moved or removed like on the server
    void applySnapshot(const Snapshot &snapshot, const SkinSprites &skins, uint8_t mySlot, std::size_t mySkin);

    // the whole arena, with the view of the camera
    void draw(sf::RenderWindow &window, const Hud &hud, const SkinSprites &skins, uint8_t mySlot, bool colorblind);

private:
    // one entity of the server and its entity in the registry
    struct Tracked {
        std::size_t entity = 0;
        EntityInfo info;
        std::size_t skin = 0;
        vec2 previousHitbox;
        bool smooth = false;     // false right after a spawn or a teleport
        bool falling = false;    // in the air and going down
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

    // bombs: one explosion being drawn
    struct Explosion {
        sf::Vector2f center;
        sf::Clock clock;
    };

    registry _registry;
    std::unordered_map<std::uint32_t, Tracked> _entities;   // key: id of the entity on the server
    std::map<std::uint32_t, const sf::Texture *> _textures; // key: texture_id of the sprites
    sf::Texture _placeholder;                               // white pixel for the rectangles
    std::uint32_t _rockTexture = 0;                         // 0: rocks are rectangles
    std::unordered_map<uint8_t, std::uint32_t> _itemTextures; // key: kind of the item, value: texture_id
    std::uint32_t _bombTexture = 0;                         // 0: bombs are rectangles
    float _explosionRadius = DEFAULT_EXPLOSION_RADIUS;
    std::vector<Explosion> _explosions;
    sf::Clock _sinceSnapshot;
};