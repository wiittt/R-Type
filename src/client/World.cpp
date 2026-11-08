/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** World
*/

#include "client/World.hpp"
#include <algorithm>
#include <cmath>
#include <utility>
#include "client/Colors.hpp"
#include "engine/components/components.hpp"
#include "engine/render/draw_list.hpp"
#include "engine/render/render_components.hpp"

static component::colors toColors(sf::Color color)
{
    return {.r=color.r, .g=color.g, .b=color.b, .a=color.a};
}

static float distance(vec2 a, vec2 b)
{
    return std::hypot(a.x - b.x, a.y - b.y);
}

World::World()
{
    // only what the engine draw list reads
    _registry.register_component<component::position>();
    _registry.register_component<component::previous_position>();
    _registry.register_component<component::sprite>();

    // the rectangles are a white pixel stretched and colored
    sf::Image pixel({1, 1}, sf::Color::White);
    if (!_placeholder.loadFromImage(pixel))
        return;
    _textures[component::DEFAULT_TEXTURE_ID] = &_placeholder;
}

void World::setRockTexture(std::uint32_t id, const sf::Texture &texture)
{
    _rockTexture = id;
    _textures[id] = &texture;
}

// skins: every player has the skin the server sends for his slot
// ours is the one chosen on the selection screen, so it is right even before the server got it
std::size_t World::skinOf(const EntityInfo &info, const std::unordered_map<uint8_t, std::size_t> &skins,
    uint8_t mySlot, std::size_t mySkin) const
{
    if (info.slot == mySlot)
        return mySkin;
    auto found = skins.find(info.slot);
    if (found == skins.end())
        return 0;
    return found->second;
}

// top-left corner of what is drawn: the animation for a player, else the hitbox itself
vec2 World::drawPosition(const EntityInfo &info, const SkinSprites &skins, std::size_t skin) const
{
    SpriteFrame frame;

    if (info.type == EntityType::PLAYER && skins[skin].frameOf(info, frame))
        return vec2{frame.topLeft.x, frame.topLeft.y};
    return vec2{info.x, info.y};
}

void World::applySnapshot(const Snapshot &snapshot, const SkinSprites &skins, uint8_t mySlot, std::size_t mySkin)
{
    std::unordered_map<std::uint32_t, Tracked> next;
    std::unordered_map<uint8_t, std::size_t> playerSkins;

    // skins: the skin of each slot, a skin the client does not know is the first one
    for (const PlayerInfo &player : snapshot.players) {
        std::size_t skin = player.skin;

        if (skin >= SKIN_COUNT)
            skin = 0;
        playerSkins[player.slot] = skin;
    }

    for (const EntityInfo &info : snapshot.entities) {
        auto found = _entities.find(info.id);
        Tracked tracked;
        // a server id can be reused by another kind of entity: then it is a new one
        bool known = found != _entities.end() && found->second.info.type == info.type;

        if (known) {
            tracked = found->second;
            _entities.erase(found);
        } else {
            entity_t entity = _registry.spawn_entity();

            tracked.entity = entity;
            _registry.add_component(entity, component::position{});
            _registry.add_component(entity, component::previous_position{});
            _registry.add_component(entity, component::sprite{});
        }

        component::position &position = *_registry.get_components<component::position>()[tracked.entity];
        component::previous_position &previous =
            *_registry.get_components<component::previous_position>()[tracked.entity];
        vec2 hitbox{info.x, info.y};
        vec2 oldHitbox{tracked.info.x, tracked.info.y};

        // interpolation: the engine draws between the last position and the new one
        // after a spawn or a respawn the entity is drawn where it is, without sliding across the screen
        tracked.smooth = known && distance(oldHitbox, hitbox) < TELEPORT_DISTANCE;
        previous.p = position.p;
        previous.initialized = tracked.smooth;
        tracked.previousHitbox = oldHitbox;

        tracked.info = info;
        tracked.skin = skinOf(info, playerSkins, mySlot, mySkin);
        position.p = drawPosition(info, skins, tracked.skin);
        next[info.id] = tracked;
    }

    // what the server no longer sends is gone (projectile that hit, rock that fell, player out)
    for (const auto &[id, tracked] : _entities)
        _registry.kill_entity(_registry.entity_from_index(tracked.entity));
    _entities = std::move(next);
    _sinceSnapshot.restart();
}

// how far we are between the last snapshot and the next one, from 0 to 1
float World::alpha() const
{
    return std::min(_sinceSnapshot.getElapsedTime().asSeconds() / SNAPSHOT_INTERVAL, 1.f);
}

// what the engine draw list needs to know about this entity: texture, part of it, size, color and layer
void World::fillSprite(const Tracked &tracked, const SkinSprites &skins, bool colorblind)
{
    component::sprite &sprite = *_registry.get_components<component::sprite>()[tracked.entity];
    const EntityInfo &info = tracked.info;
    SpriteFrame frame;

    sprite.visible = true;

    // players: the current image of their animation, blue while they shield
    if (info.type == EntityType::PLAYER && skins[tracked.skin].frameOf(info, frame)) {
        std::uint32_t id = SKIN_TEXTURE_BASE + static_cast<std::uint32_t>(tracked.skin) * TEXTURES_PER_SKIN
            + static_cast<std::uint32_t>(frame.state);
        float width = frame.size.x;

        // a negative width tells the drawing to mirror the image
        if (frame.flipped)
            width = -width;
        _textures[id] = frame.texture;
        sprite.texture_id = id;
        sprite.source.top_left = vec2{static_cast<float>(frame.rect.position.x), static_cast<float>(frame.rect.position.y)};
        sprite.source.size = vec2{static_cast<float>(frame.rect.size.x), static_cast<float>(frame.rect.size.y)};
        sprite.display_size = vec2{width, frame.size.y};
        sprite.color = toColors(spriteTint(info));
        sprite.layer = LAYER_PLAYER;
        return;
    }

    // rocks: their texture when the config has one
    sprite.display_size = vec2{static_cast<float>(info.width), static_cast<float>(info.height)};
    sprite.color = toColors(sf::Color::White);
    if (info.type == EntityType::ROCK && _rockTexture != 0) {
        sf::Vector2u size = _textures[_rockTexture]->getSize();

        sprite.texture_id = _rockTexture;
        sprite.source.top_left = vec2{0.f, 0.f};
        sprite.source.size = vec2{static_cast<float>(size.x), static_cast<float>(size.y)};
        sprite.layer = LAYER_ROCK;
        return;
    }

    // everything else: a colored rectangle of the size of its hitbox
    sprite.texture_id = component::DEFAULT_TEXTURE_ID;
    sprite.source.top_left = vec2{0.f, 0.f};
    sprite.source.size = vec2{1.f, 1.f};
    sprite.layer = LAYER_PLAYER;
    if (info.type == EntityType::PLATFORM) {
        sprite.color = toColors(sf::Color(90, 90, 90));
        sprite.layer = LAYER_PLATFORM;
    } else if (info.type == EntityType::PROJECTILE) {
        sprite.color = toColors(sf::Color(255, 220, 0));
        sprite.layer = LAYER_PROJECTILE;
    } else if (info.type == EntityType::ROCK) {
        sprite.color = toColors(sf::Color(130, 90, 50));
        sprite.layer = LAYER_ROCK;
    } else if (info.state == smashPacket::EntityState::SHIELD) {
        sprite.color = toColors(shieldColor());
    } else {
        sprite.color = toColors(slotColor(info.slot, colorblind));
    }
}

// the engine says what to draw and in which order, SFML draws it
void World::drawItems(sf::RenderWindow &window)
{
    for (const draw_item &item : build_draw_list(_registry, alpha())) {
        const component::sprite &sprite = item.sprite;
        auto found = _textures.find(sprite.texture_id);

        if (found == _textures.end() || sprite.source.size.x <= 0.f || sprite.source.size.y <= 0.f)
            continue;
        sf::Sprite shape(*found->second);
        sf::Vector2f position{item.position.x, item.position.y};
        float width = std::abs(sprite.display_size.x);
        float scaleX = width / sprite.source.size.x;
        float scaleY = sprite.display_size.y / sprite.source.size.y;

        // mirrored: a negative scale draws to the left of the position, so it starts at the right edge
        if (sprite.display_size.x < 0.f) {
            scaleX = -scaleX;
            position.x += width;
        }
        shape.setTextureRect(sf::IntRect(
            {static_cast<int>(sprite.source.top_left.x), static_cast<int>(sprite.source.top_left.y)},
            {static_cast<int>(sprite.source.size.x), static_cast<int>(sprite.source.size.y)}));
        shape.setScale({scaleX, scaleY});
        shape.setPosition(position);
        shape.setColor(sf::Color(sprite.color.r, sprite.color.g, sprite.color.b, sprite.color.a));
        window.draw(shape);
    }
}

// colorblind: the name above each character, so the players are not told apart by the color only
// and a small white arrow above our own one
void World::drawNames(sf::RenderWindow &window, const Hud &hud, uint8_t mySlot, bool colorblind) const
{
    float progress = alpha();

    for (const auto &[id, tracked] : _entities) {
        const EntityInfo &info = tracked.info;

        if (info.type != EntityType::PLAYER)
            continue;
        // the same smoothing as the draw list, so the name stays on the character
        vec2 hitbox{info.x, info.y};
        if (tracked.smooth)
            hitbox = tracked.previousHitbox + (hitbox - tracked.previousHitbox) * progress;
        float centerX = hitbox.x + info.width / 2.f;

        hud.drawCenteredText(window, playerName(info.slot), 18, slotColor(info.slot, colorblind),
            {centerX, hitbox.y - 34.f});
        if (info.slot != mySlot)
            continue;
        sf::CircleShape arrow(8.f, 3);
        arrow.setOrigin({8.f, 8.f});
        arrow.setRotation(sf::degrees(180.f));
        arrow.setPosition({centerX, hitbox.y - 14.f});
        arrow.setFillColor(sf::Color::White);
        window.draw(arrow);
    }
}

void World::draw(sf::RenderWindow &window, const Hud &hud, const SkinSprites &skins, uint8_t mySlot, bool colorblind)
{
    for (const auto &[id, tracked] : _entities)
        fillSprite(tracked, skins, colorblind);
    drawItems(window);
    drawNames(window, hud, mySlot, colorblind);
}