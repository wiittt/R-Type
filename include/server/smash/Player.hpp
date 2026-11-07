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
#include <optional>
#include <vector>
#include "protocol/Protocol.hpp"

// A connected client
struct Player {
    uint8_t slot = 0;       // 0 to 3: color and place on the HUD
    bool ready = false;
    uint8_t buttons = 0;    // last PLAYER_INPUT, smashPacket::Button bitmask
    std::optional<uint16_t> lastInputSequence; // empty until its first PLAYER_INPUT in this room
    bool facingLeft = false;
    bool attackHeld = false; // ATTACK was down last tick: one press, one attack
    bool specialHeld = false; // same for SPECIAL: one press, one projectile
    std::size_t entity = 0; // its character in the registry
    std::optional<std::size_t> attack;  // hitbox entity of the attack in progress
    std::vector<std::size_t> attackHits; // characters it already hit
    float stateTimer = 0.F; // s left in ATTACK, SPECIAL_ATTACK or HIT before going back to IDLE
    std::chrono::steady_clock::time_point lastSeen = std::chrono::steady_clock::now();

    // Match (HandleMatch.cpp)
    int livesBeforeStep = 0; // lives before the systems run: ko_system took one if it went down
    uint8_t lastHitBy = smashPacket::NO_SLOT; // slot credited with the KO if it falls
    int kos = 0;   // timer mode: players it knocked out
    int falls = 0; // timer mode: times it fell
};

#endif /* !PLAYER_HPP_ */
