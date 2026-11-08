/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Colors
*/


#include "client/Colors.hpp"

// shield: blue tint of the skin, and color of the rectangle without sprites
static const sf::Color SHIELD_TINT(110, 170, 255);
static const sf::Color SHIELD_COLOR(0, 120, 255);

// one color per slot (4 players max)
static const sf::Color SLOT_COLORS[4] = {
    sf::Color::Red, sf::Color::Cyan, sf::Color::Green, sf::Color::Yellow
};

// colorblind: the same slots with colors any colorblind player can tell apart (Okabe-Ito palette)
static const sf::Color COLORBLIND_COLORS[4] = {
    sf::Color(230, 159, 0),     // orange
    sf::Color(0, 114, 178),     // blue
    sf::Color(204, 121, 167),   // pink
    sf::Color(240, 228, 66)     // yellow
};

sf::Color slotColor(uint8_t slot, bool colorblind)
{
    if (slot >= 4)
        return sf::Color::White;
    if (colorblind)
        return COLORBLIND_COLORS[slot];
    return SLOT_COLORS[slot];
}

sf::Color spriteTint(const EntityInfo &entity)
{
    if (entity.state == smashPacket::EntityState::SHIELD)
        return SHIELD_TINT;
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