/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** SpriteRenderer
*/

#pragma once

#include <SFML/Graphics.hpp>
#include <map>
#include <optional>
#include <string>
#include "protocol/Protocol.hpp"

using smashPacket::EntityInfo;
using smashPacket::EntityState;

// time each image of an animation stays on screen, in seconds
inline constexpr float FRAME_DURATION = 0.08f;

// which image of which animation to show for a player, and where
struct SpriteFrame {
    const sf::Texture *texture = nullptr;
    EntityState state = EntityState::IDLE; // IDLE if the state has no animation
    sf::IntRect rect; // the image in the strip
    sf::Vector2f topLeft; // in the world
    sf::Vector2f size; // always positive
    bool flipped = false; // turned to the left
    bool falling = false; // fall animation instead of the jump one
};

// one animation per state, each one a png strip of square images
class SpriteRenderer {
public:
    // false if the folder has no animation
    bool load(const std::string &folder);

    // false if there is no sprite, the character is as tall as the hitbox
    // falling uses fall.png instead of jump.png if the skin has it
    bool frameOf(const EntityInfo &entity, SpriteFrame &frame, bool falling = false) const;

    // false if there is no sprite
    bool drawPlayer(sf::RenderWindow &window, const EntityInfo &entity, sf::Color color) const;

private:
    void measureBody(const sf::Image &image);

    std::map<EntityState, sf::Texture> _textures;
    std::optional<sf::Texture> _fall;  // the server sends JUMP in the air, it has no fall state
    sf::Clock _clock;
    float _frameSize = 0.f;

    // where the body is inside one image, in pixels
    float _bodyCenterX = 0.f;
    float _bodyTop = 0.f;
    float _bodyBottom = 0.f;
};