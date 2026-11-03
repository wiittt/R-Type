/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Controls
*/

#pragma once

#include <SFML/Graphics.hpp>
#include <array>
#include <cstdint>
#include <string>
#include "client/Hud.hpp"
#include "client/client.hpp"

// place of the pause menu on the screen
inline constexpr float MENU_TITLE_Y = 150.f;
inline constexpr float MENU_TOP = 260.f;
inline constexpr float MENU_LINE_HEIGHT = 45.f;
inline constexpr float MENU_COLUMN_GAP = 120.f;

// one action, the key that does it and its bit in the protocol
struct KeyBinding {
    std::string name;
    sf::Keyboard::Key key;
    uint8_t button;
};

// keys of the player and the pause menu to change them
class Controls {
public:
    Controls();

    // one bit per action whose key is held down
    uint8_t readKeyboard() const;

    // a key pressed in the pause menu: move, choose or set a key
    void handleKey(sf::Keyboard::Key key);

    // true while the menu waits for the new key of an action
    bool isWaitingForKey() const;

    // the pause menu over the game
    void draw(sf::RenderWindow &window, const Hud &hud) const;

private:
    std::array<KeyBinding, 6> _bindings;
    std::size_t _selected = 0;
    bool _waitingForKey = false;
};