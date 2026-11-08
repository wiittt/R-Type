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

// color of a player slot, the colorblind palette if the option is on
sf::Color slotColor(uint8_t slot, bool colorblind);

// shield: the tint of a character sprite, blue while he is protected
sf::Color spriteTint(const EntityInfo &entity);

// shield: color of a character drawn as a rectangle while he is protected
sf::Color shieldColor();

// "P1", "P2"... from a slot
std::string playerName(uint8_t slot);