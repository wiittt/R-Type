/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Input
*/

#include "client/Input.hpp"
#include <SFML/Window/Joystick.hpp>
#include "client/client.hpp"

uint8_t readController()
{
    uint8_t buttons = 0;

    if (!sf::Joystick::isConnected(CONTROLLER_ID))
        return buttons;

    // axes go from -100 to 100
    float stickX = sf::Joystick::getAxisPosition(CONTROLLER_ID, sf::Joystick::Axis::X);
    float padX = sf::Joystick::getAxisPosition(CONTROLLER_ID, sf::Joystick::Axis::PovX);
    if (stickX < -STICK_DEADZONE || padX < -STICK_DEADZONE)
        buttons |= Button::LEFT;
    if (stickX > STICK_DEADZONE || padX > STICK_DEADZONE)
        buttons |= Button::RIGHT;

    // positive y is down
    float stickY = sf::Joystick::getAxisPosition(CONTROLLER_ID, sf::Joystick::Axis::Y);
    if (stickY > STICK_DOWN_DEADZONE)
        buttons |= Button::DOWN;

    if (sf::Joystick::isButtonPressed(CONTROLLER_ID, PS_CROSS))
        buttons |= Button::JUMP;
    if (sf::Joystick::isButtonPressed(CONTROLLER_ID, PS_SQUARE))
        buttons |= Button::ATTACK;
    if (sf::Joystick::isButtonPressed(CONTROLLER_ID, PS_CIRCLE))
        buttons |= Button::SPECIAL;
    if (sf::Joystick::isButtonPressed(CONTROLLER_ID, PS_R1))
        buttons |= Button::SHIELD;
    return buttons;
}

uint8_t readButtons(const Controls &controls, bool windowFocused)
{
    // ignore keys pressed in another window
    if (!windowFocused)
        return 0;
    return controls.readKeyboard() | readController();
}