/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Arena
*/

#ifndef BLASTGRID_ARENA_HPP_
#define BLASTGRID_ARENA_HPP_

#include <array>
#include <cstddef>
#include <string>
#include <vector>
#include "blastgrid/Components.hpp"

namespace blastgrid {

constexpr int MIN_ARENA_SIZE = 5;
constexpr std::size_t ARENA_SPAWNS = 4;
constexpr float DEFAULT_CRATE_CHANCE = 0.7F;

struct arena {
    std::string name;
    std::vector<std::string> rows;
    float crate_chance = DEFAULT_CRATE_CHANCE;
    std::array<cell, ARENA_SPAWNS> spawns{};

    [[nodiscard]] int width() const
    {
        return rows.empty() ? 0 : static_cast<int>(rows.front().size());
    }

    [[nodiscard]] int height() const
    {
        return static_cast<int>(rows.size());
    }
};

class arena_loader {
    public:
        static auto parse_arena(std::string const &text) -> arena;
        static auto load_arena(std::string const &path) -> arena;
        static auto load_arenas(std::string const &directory) -> std::vector<arena>;
};

}

#endif
