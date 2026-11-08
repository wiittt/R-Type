/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Player
*/

#ifndef BLASTGRID_PLAYER_HPP_
#define BLASTGRID_PLAYER_HPP_

#include <cstddef>
#include <cstdint>
#include <optional>
#include "blastgrid/Protocol.hpp"

namespace blastgrid {

struct Player {
    uint8_t slot = 0;
    bool ready = false;
    uint8_t buttons = 0;
    std::optional<uint16_t> lastInputSequence;
    bool bombHeld = false;
    blastPacket::Direction facing = blastPacket::Direction::DOWN;
    std::size_t entity = 0;
    bool alive = true;
    uint8_t wins = 0;
    int bombs = 0;
    int range = 0;
    int speed = 0;
};

}

#endif
