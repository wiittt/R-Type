/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Colors
*/

#include "client/Colors.hpp"

// blue tint of the skin with a shield, and color of the rectangle without sprites
static const sf::Color SHIELD_TINT(110, 170, 255);
static const sf::Color SHIELD_COLOR(0, 120, 255);

// how much of the slot color goes on the skin in colorblind mode, from 0 to 1
static const float COLORBLIND_TINT_STRENGTH = 0.6f;

static const sf::Color SLOT_COLORS[4] = {
    sf::Color::Red, sf::Color::Cyan, sf::Color::Green, sf::Color::Yellow
};

// Okabe-Ito palette, easy to tell apart for colorblind players
static const sf::Color COLORBLIND_COLORS[4] = {
    sf::Color(230, 159, 0),     // orange
    sf::Color(0, 114, 178),     // blue
    sf::Color(204, 121, 167),   // pink
    sf::Color(240, 228, 66)     // yellow
};

// mix of white and the color, so the skin stays readable
static sf::Color lightTint(sf::Color color, float strength)
{
    auto mix = [strength](std::uint8_t value) {
        return static_cast<std::uint8_t>(255.f + (value - 255.f) * strength);
    };

    return sf::Color(mix(color.r), mix(color.g), mix(color.b));
}

sf::Color slotColor(uint8_t slot, bool colorblind)
{
    if (slot >= 4)
        return sf::Color::White;
    if (colorblind)
        return COLORBLIND_COLORS[slot];
    return SLOT_COLORS[slot];
}

sf::Color spriteTint(const EntityInfo &entity, bool colorblind)
{
    if (entity.state == smashPacket::EntityState::SHIELD)
        return SHIELD_TINT;
    if (colorblind)
        return lightTint(slotColor(entity.slot, true), COLORBLIND_TINT_STRENGTH);
    // white keeps the real colors of the skin
    return sf::Color::White;
}

sf::Color shieldColor()
{
    return SHIELD_COLOR;
}

std::string playerName(uint8_t slot)
{
    return "P" + std::to_string(slot + 1);
}