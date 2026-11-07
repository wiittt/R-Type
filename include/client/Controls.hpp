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

// place of the menu on the screen
inline constexpr float MENU_TITLE_Y = 110.f;
inline constexpr float MENU_TOP = 200.f;
inline constexpr float MENU_LINE_HEIGHT = 42.f;
inline constexpr float MENU_COLUMN_GAP = 140.f;

// lines of the menu: the keys first, then the options
inline constexpr std::size_t KEY_COUNT = 7;
inline constexpr std::size_t COLORBLIND_LINE = KEY_COUNT;
inline constexpr std::size_t MUSIC_LINE = KEY_COUNT + 1;
inline constexpr std::size_t EFFECTS_LINE = KEY_COUNT + 2;
inline constexpr std::size_t MENU_LINES = KEY_COUNT + 3;

// sound: volumes from 0 to 100, changed 10 by 10
inline constexpr int VOLUME_STEP = 10;
inline constexpr int DEFAULT_MUSIC_VOLUME = 50;
inline constexpr int DEFAULT_EFFECTS_VOLUME = 70;

// one action, the key that does it and its bit in the protocol
struct KeyBinding {
    std::string name;
    sf::Keyboard::Key key;
    uint8_t button;
};

// keys and options of the player and the menu to change them
// the same menu is used for the pause and for the settings at launch
class Controls {
public:
    Controls();

    // one bit per action whose key is held down
    uint8_t readKeyboard() const;

    // a key pressed in the menu: move, set a key, switch an option or change a volume
    void handleKey(sf::Keyboard::Key key);

    // true while the menu waits for the new key of an action
    bool isWaitingForKey() const;

    // true when the colors for colorblind players are chosen
    bool isColorblind() const;

    // sound: volumes from 0 to 100
    int getMusicVolume() const;
    int getEffectsVolume() const;

    // the menu over the screen, with its title ("Paused", "Settings")
    void draw(sf::RenderWindow &window, const Hud &hud, const std::string &title) const;

private:
    // add step to the volume of the selected line, between 0 and 100
    void changeVolume(int step);

    // one line of the menu: its name on the left, its value on the right
    void drawLine(sf::RenderWindow &window, const Hud &hud, std::size_t line,
        const std::string &name, const std::string &value) const;

    std::array<KeyBinding, KEY_COUNT> _bindings;
    std::size_t _selected = 0;
    bool _waitingForKey = false;
    bool _colorblind = false;
    int _musicVolume = DEFAULT_MUSIC_VOLUME;
    int _effectsVolume = DEFAULT_EFFECTS_VOLUME;
};