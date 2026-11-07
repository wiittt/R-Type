/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Controls
*/

#include "client/Controls.hpp"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <map>
#include <optional>

// name of a key as written on the keyboard
static std::string keyName(sf::Keyboard::Key key)
{
    return sf::Keyboard::getDescription(sf::Keyboard::delocalize(key)).toAnsiString();
}

// config: "Left" and "left" are the same name
static std::string toLower(const std::string &text)
{
    std::string lower = text;

    for (char &letter : lower)
        letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
    return lower;
}

// config: the SFML key of a name written in config/engine.json ("Q", "Space", "Left"...)
// nothing if the name is unknown
static std::optional<sf::Keyboard::Key> keyFromName(const std::string &name)
{
    std::map<std::string, sf::Keyboard::Key> keys = {
        {"left", sf::Keyboard::Key::Left}, {"right", sf::Keyboard::Key::Right},
        {"up", sf::Keyboard::Key::Up}, {"down", sf::Keyboard::Key::Down},
        {"space", sf::Keyboard::Key::Space}, {"enter", sf::Keyboard::Key::Enter},
        {"tab", sf::Keyboard::Key::Tab}, {"backspace", sf::Keyboard::Key::Backspace},
        {"lshift", sf::Keyboard::Key::LShift}, {"rshift", sf::Keyboard::Key::RShift},
        {"lcontrol", sf::Keyboard::Key::LControl}, {"rcontrol", sf::Keyboard::Key::RControl},
        {"lalt", sf::Keyboard::Key::LAlt}, {"ralt", sf::Keyboard::Key::RAlt},
    };

    // the letters A to Z and the digits 0 to 9 follow each other in sf::Keyboard::Key
    for (int i = 0; i < 26; i++)
        keys[std::string(1, static_cast<char>('a' + i))] = static_cast<sf::Keyboard::Key>(static_cast<int>(sf::Keyboard::Key::A) + i);
    for (int i = 0; i < 10; i++)
        keys[std::string(1, static_cast<char>('0' + i))] = static_cast<sf::Keyboard::Key>(static_cast<int>(sf::Keyboard::Key::Num0) + i);

    auto found = keys.find(toLower(name));
    if (found == keys.end())
        return std::nullopt;
    return found->second;
}

Controls::Controls()
{
    // default keys
    _bindings = {{
        {"Left", sf::Keyboard::Key::Left, Button::LEFT},
        {"Right", sf::Keyboard::Key::Right, Button::RIGHT},
        {"Jump", sf::Keyboard::Key::Up, Button::JUMP},
        {"Attack", sf::Keyboard::Key::W, Button::ATTACK},
        {"Special", sf::Keyboard::Key::X, Button::SPECIAL},
        {"Shield", sf::Keyboard::Key::C, Button::SHIELD},
        {"Down", sf::Keyboard::Key::Down, Button::DOWN},
    }};
}

void Controls::applyBindings(const std::map<std::string, std::string> &keys)
{
    for (KeyBinding &binding : _bindings) {
        // the action in the config has the name of the menu line in lower case ("left", "jump"...)
        auto found = keys.find(toLower(binding.name));
        if (found == keys.end())
            continue;

        // an unknown key name keeps the default key
        std::optional<sf::Keyboard::Key> key = keyFromName(found->second);
        if (!key) {
            std::cerr << "Unknown key " << found->second << " for " << found->first
                << ", default key used" << std::endl;
            continue;
        }
        binding.key = *key;
    }
}

uint8_t Controls::readKeyboard() const
{
    uint8_t buttons = 0;

    for (const KeyBinding &binding : _bindings) {
        if (sf::Keyboard::isKeyPressed(binding.key))
            buttons |= binding.button;
    }
    return buttons;
}

void Controls::handleKey(sf::Keyboard::Key key)
{
    if (key == sf::Keyboard::Key::Unknown)
        return;

    // waiting for the new key of the selected action
    if (_waitingForKey) {
        // Escape cancels and P stays the menu key
        if (key == sf::Keyboard::Key::Escape) {
            _waitingForKey = false;
            return;
        }
        if (key == sf::Keyboard::Key::P)
            return;
        _bindings[_selected].key = key;
        _waitingForKey = false;
        return;
    }

    // move in the list
    if (key == sf::Keyboard::Key::Up && _selected > 0)
        _selected--;
    if (key == sf::Keyboard::Key::Down && _selected + 1 < MENU_LINES)
        _selected++;

    // sound: Left and Right change the volume of a volume line
    if (key == sf::Keyboard::Key::Left)
        changeVolume(-VOLUME_STEP);
    if (key == sf::Keyboard::Key::Right)
        changeVolume(VOLUME_STEP);

    // Enter switches the colorblind option, or waits for the new key of an action
    if (key != sf::Keyboard::Key::Enter)
        return;
    if (_selected == COLORBLIND_LINE)
        _colorblind = !_colorblind;
    else if (_selected < KEY_COUNT)
        _waitingForKey = true;
}

void Controls::changeVolume(int step)
{
    int *volume = nullptr;

    if (_selected == MUSIC_LINE)
        volume = &_musicVolume;
    if (_selected == EFFECTS_LINE)
        volume = &_effectsVolume;
    if (volume == nullptr)
        return;
    *volume = std::clamp(*volume + step, 0, 100);
}

bool Controls::isWaitingForKey() const
{
    return _waitingForKey;
}

bool Controls::isColorblind() const
{
    return _colorblind;
}

int Controls::getMusicVolume() const
{
    return _musicVolume;
}

int Controls::getEffectsVolume() const
{
    return _effectsVolume;
}

void Controls::drawLine(sf::RenderWindow &window, const Hud &hud, std::size_t line,
    const std::string &name, const std::string &value) const
{
    sf::Vector2f size = window.getView().getSize();
    sf::Color color = sf::Color::White;
    float y = MENU_TOP + line * MENU_LINE_HEIGHT;

    // the selected line is in yellow
    if (line == _selected)
        color = sf::Color::Yellow;
    hud.drawCenteredText(window, name, 28, color, {size.x / 2.f - MENU_COLUMN_GAP, y});
    hud.drawCenteredText(window, value, 28, color, {size.x / 2.f + MENU_COLUMN_GAP, y});
}

void Controls::draw(sf::RenderWindow &window, const Hud &hud, const std::string &title) const
{
    // size of the HUD view, not of the window in pixels
    sf::Vector2f size = window.getView().getSize();

    // dark layer over the whole screen
    sf::RectangleShape overlay(size);
    overlay.setFillColor(sf::Color(0, 0, 0, 170));
    window.draw(overlay);

    hud.drawCenteredText(window, title, 56, sf::Color::White, {size.x / 2.f, MENU_TITLE_Y});

    // one line per action: its name and its key
    for (std::size_t i = 0; i < KEY_COUNT; i++) {
        std::string key = keyName(_bindings[i].key);

        if (i == _selected && _waitingForKey)
            key = "press a key...";
        drawLine(window, hud, i, _bindings[i].name, key);
    }

    // the options under the keys
    std::string colorblind = "OFF";
    if (_colorblind)
        colorblind = "ON";
    drawLine(window, hud, COLORBLIND_LINE, "Colorblind mode", colorblind);
    drawLine(window, hud, MUSIC_LINE, "Music volume", std::to_string(_musicVolume) + "%");
    drawLine(window, hud, EFFECTS_LINE, "Effects volume", std::to_string(_effectsVolume) + "%");

    hud.drawCenteredText(window, "Up/Down: choose   Enter: change   Left/Right: volume   P/Escape: close", 20,
        sf::Color(180, 180, 180), {size.x / 2.f, size.y - 60.f});
}