/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** CharacterSelect
*/

#pragma once

#include <SFML/Graphics.hpp>
#include <array>
#include <cstddef>
#include "client/Hud.hpp"
#include "client/SpriteRenderer.hpp"
#include "client/client.hpp"

inline constexpr std::size_t SKIN_COUNT = 4;

// asset is the name in config/engine.json, its path is the folder of the animations
struct Skin {
    const char *name;
    const char *asset;
};

// in the order of the selection screen
inline constexpr std::array<Skin, SKIN_COUNT> SKINS = {{
    {"Knight", "skin_knight"},
    {"Fighter", "skin_fighter"},
    {"Warrior", "skin_warrior"},
    {"Rogue", "skin_rogue"},
}};

using SkinSprites = std::array<SpriteRenderer, SKIN_COUNT>;

inline constexpr float SELECT_TITLE_Y = 120.f;
inline constexpr float SELECT_CARD_TOP = 200.f;
inline constexpr float SELECT_CARD_WIDTH = 220.f;
inline constexpr float SELECT_CARD_HEIGHT = 320.f;
inline constexpr float SELECT_CARD_GAP = 30.f;

// size of the character in a card, like a hitbox
inline constexpr float PREVIEW_WIDTH = 50.f;
inline constexpr float PREVIEW_HEIGHT = 180.f;

// the screen at launch where the player chooses his character
class CharacterSelect {
public:
    // Left and Right change the character, Enter confirms
    void handleKey(sf::Keyboard::Key key);

    bool isConfirmed() const;

    // from 0 to SKIN_COUNT - 1
    std::size_t getSelected() const;

    // one card per character, the selected one framed in yellow
    void draw(sf::RenderWindow &window, const Hud &hud, SkinSprites &skins) const;

private:
    std::size_t _selected = 0;
    bool _confirmed = false;
};