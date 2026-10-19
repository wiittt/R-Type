/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** SpriteRenderer
*/

#pragma once

#include <SFML/Graphics.hpp>
#include <map>
#include <string>
#include "protocol/Protocol.hpp"

using smashPacket::EntityInfo;
using smashPacket::EntityState;

// time each image of an animation stays on screen, in seconds
inline constexpr float FRAME_DURATION = 0.08f;

// draws the players with one animation per state
// each animation is a png strip of square images
class SpriteRenderer {
public:
    // load the animations of the folder false if there is none
    bool load(const std::string &folder);

    // draw one player false if there is no sprite for him
    bool drawPlayer(sf::RenderWindow &window, const EntityInfo &entity, sf::Color color);

private:
    void measureBody(const sf::Image &image);

    std::map<EntityState, sf::Texture> _textures;
    sf::Clock _clock;
    float _frameSize = 0.f;

    // where the character is inside one image in pixels
    float _bodyCenterX = 0.f;
    float _bodyTop = 0.f;
    float _bodyBottom = 0.f;
};