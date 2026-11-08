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

// what to show of one player right now: which image of which animation, and where
struct SpriteFrame {
    const sf::Texture *texture = nullptr;
    EntityState state = EntityState::IDLE;  // the animation used, IDLE if the state has none
    sf::IntRect rect;                       // the image of the strip
    sf::Vector2f topLeft;                   // where the image goes in the world
    sf::Vector2f size;                      // its size on screen, always positive
    bool flipped = false;                   // turned to the left
    bool falling = false;                   // the fall animation is used instead of the jump one
};

// draws the players with one animation per state
// each animation is a png strip of square images
class SpriteRenderer {
public:
    // load the animations of the folder false if there is none
    bool load(const std::string &folder);

    // the image to show for this player now, false if there is no sprite for him
    // the character is as tall as the hitbox, his feet on its bottom
    // falling: in the air and going down, the fall animation replaces the jump one if the skin has it
    bool frameOf(const EntityInfo &entity, SpriteFrame &frame, bool falling = false) const;

    // draw one player false if there is no sprite for him
    bool drawPlayer(sf::RenderWindow &window, const EntityInfo &entity, sf::Color color) const;

private:
    void measureBody(const sf::Image &image);

    std::map<EntityState, sf::Texture> _textures;
    std::optional<sf::Texture> _fall;     // fall.png: the server has no FALL state, it sends JUMP in the air
    sf::Clock _clock;
    float _frameSize = 0.f;

    // where the character is inside one image in pixels
    float _bodyCenterX = 0.f;
    float _bodyTop = 0.f;
    float _bodyBottom = 0.f;
};