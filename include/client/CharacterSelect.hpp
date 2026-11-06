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
#include <string>
#include "client/Hud.hpp"
#include "client/SpriteRenderer.hpp"
#include "client/client.hpp"

// number of characters to choose from
inline constexpr std::size_t SKIN_COUNT = 4;

// place of the cards on the screen
inline constexpr float SELECT_TITLE_Y = 120.f;
inline constexpr float SELECT_CARD_TOP = 200.f;
inline constexpr float SELECT_CARD_WIDTH = 220.f;
inline constexpr float SELECT_CARD_HEIGHT = 320.f;
inline constexpr float SELECT_CARD_GAP = 30.f;

// size of the character shown in a card, like a hitbox
inline constexpr float PREVIEW_WIDTH = 50.f;
inline constexpr float PREVIEW_HEIGHT = 180.f;

// one character: its name and the color of its sprite
struct Skin {
    std::string name;
    sf::Color color;
};

// the screen at launch where the player chooses his character
class CharacterSelect {
public:
    CharacterSelect();

    // Left and Right change the character, Enter confirms it
    void handleKey(sf::Keyboard::Key key);

    // true once the player pressed Enter
    bool isConfirmed() const;

    // number of the chosen character, from 0 to SKIN_COUNT - 1
    std::size_t getSelected() const;

    // one card per character, the selected one framed in yellow
    void draw(sf::RenderWindow &window, const Hud &hud, SpriteRenderer &sprites) const;

private:
    std::array<Skin, SKIN_COUNT> _skins;
    std::size_t _selected = 0;
    bool _confirmed = false;
};