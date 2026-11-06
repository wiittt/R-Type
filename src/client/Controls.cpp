/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Controls
*/

#include "client/Controls.hpp"

// name of a key as written on the keyboard
static std::string keyName(sf::Keyboard::Key key)
{
    return sf::Keyboard::getDescription(sf::Keyboard::delocalize(key)).toAnsiString();
}

Controls::Controls()
{
    // default keys
    _bindings = {{
        {"Left", sf::Keyboard::Key::Left, Button::LEFT},
        {"Right", sf::Keyboard::Key::Right, Button::RIGHT},
        {"Jump", sf::Keyboard::Key::Up, Button::JUMP},
        {"Attack", sf::Keyboard::Key::X, Button::ATTACK},
        {"Special", sf::Keyboard::Key::C, Button::SPECIAL},
        {"Shield", sf::Keyboard::Key::V, Button::SHIELD},
    }};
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

    // move in the list or choose the action to change
    if (key == sf::Keyboard::Key::Up && _selected > 0)
        _selected--;
    if (key == sf::Keyboard::Key::Down && _selected + 1 < _bindings.size())
        _selected++;
    if (key == sf::Keyboard::Key::Enter)
        _waitingForKey = true;
}

bool Controls::isWaitingForKey() const
{
    return _waitingForKey;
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

    // one line per action: its name and its key, the selected one in yellow
    for (std::size_t i = 0; i < _bindings.size(); i++) {
        sf::Color color = sf::Color::White;
        std::string key = keyName(_bindings[i].key);

        if (i == _selected) {
            color = sf::Color::Yellow;
            if (_waitingForKey)
                key = "press a key...";
        }
        float y = MENU_TOP + i * MENU_LINE_HEIGHT;
        hud.drawCenteredText(window, _bindings[i].name, 28, color, {size.x / 2.f - MENU_COLUMN_GAP, y});
        hud.drawCenteredText(window, key, 28, color, {size.x / 2.f + MENU_COLUMN_GAP, y});
    }

    hud.drawCenteredText(window, "Up/Down: choose   Enter: change key   P: close", 20,
        sf::Color(180, 180, 180), {size.x / 2.f, size.y - 80.f});
}