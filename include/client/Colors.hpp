/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Colors
*/

#pragma once

#include <SFML/Graphics.hpp>
#include <cstdint>
#include <string>
#include "client/client.hpp"

sf::Color slotColor(uint8_t slot, bool colorblind);

// blue while he shields, the slot color in colorblind mode, white otherwise to keep the real colors
sf::Color spriteTint(const EntityInfo &entity, bool colorblind);

// color of a character drawn as a rectangle while he shields
sf::Color shieldColor();

// "P1", "P2"... from a slot
std::string playerName(uint8_t slot);