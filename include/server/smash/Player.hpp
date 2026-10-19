/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** Player
*/

#ifndef PLAYER_HPP_
#define PLAYER_HPP_

#include <chrono>
#include <cstddef>
#include <cstdint>

// A connected client
struct Player {
    uint8_t slot = 0;       // 0 to 3: color and place on the HUD
    bool ready = false;
    uint8_t buttons = 0;    // last PLAYER_INPUT, smashPacket::Button bitmask
    bool facingLeft = false;
    std::size_t entity = 0; // its character in the registry
    std::chrono::steady_clock::time_point lastSeen = std::chrono::steady_clock::now();
};

#endif /* !PLAYER_HPP_ */
