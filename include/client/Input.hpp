/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Input
*/

#pragma once

#include <cstdint>
#include "client/Controls.hpp"

// PS5 controller buttons held down, nothing if no controller is plugged
uint8_t readController();

// one bit per button held down (keyboard and controller), see docs/Protocol.md
uint8_t readButtons(const Controls &controls, bool windowFocused);