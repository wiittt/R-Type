/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Components
*/

#ifndef BLASTGRID_COMPONENTS_HPP_
#define BLASTGRID_COMPONENTS_HPP_

#include <cstddef>
#include <cstdint>
#include <vector>

namespace blastgrid {

constexpr float DEFAULT_SPEED = 4.F;
constexpr float DEFAULT_FUSE = 2.5F;

struct cell {
    int col = 0;
    int row = 0;

    bool operator==(const cell &other) const = default;
};

enum class tile_kind : uint8_t { floor, wall, crate, bomb_up, fire_up, speed_up };

struct board {
    int width = 0;
    int height = 0;
    std::vector<tile_kind> tiles;

    [[nodiscard]] bool inside(cell spot) const
    {
        return spot.col >= 0 && spot.row >= 0 && spot.col < width && spot.row < height;
    }

    [[nodiscard]] tile_kind &at(cell spot)
    {
        return tiles[static_cast<std::size_t>(spot.row * width + spot.col)];
    }

    [[nodiscard]] tile_kind at(cell spot) const
    {
        return tiles[static_cast<std::size_t>(spot.row * width + spot.col)];
    }
};

struct mover {
    cell from;
    cell to;
    float progress = 0.F;
    float speed = DEFAULT_SPEED;

    [[nodiscard]] bool idle() const
    {
        return from == to;
    }

    [[nodiscard]] cell current() const
    {
        return progress < 0.5F ? from : to;
    }
};

struct fuse {
    float time_left = DEFAULT_FUSE;
    int range = 1;
    uint8_t owner = 0;
};

struct flame {};

}

#endif
