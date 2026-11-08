/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Screens
*/

#pragma once

#include <SFML/Graphics.hpp>
#include <cstdint>
#include <optional>
#include <vector>
#include "client/Hud.hpp"
#include "client/client.hpp"

// how long "P2 left the game" stays on screen, in seconds
inline constexpr float LEFT_MESSAGE_TIME = 3.f;

// itemTextures has the same index as config/items.json
void drawPlayersHud(sf::RenderWindow &window, const Hud &hud, const Snapshot &snapshot,
    const std::vector<std::optional<sf::Texture>> &itemTextures, bool colorblind);

// waiting screen, 3 2 1, timer or end screen depending on the phase
void drawPhase(sf::RenderWindow &window, const Hud &hud, const Snapshot &snapshot, bool colorblind);

// a line at the bottom in the color of the player who left
void drawPlayerLeft(sf::RenderWindow &window, const Hud &hud, uint8_t slot, bool colorblind);