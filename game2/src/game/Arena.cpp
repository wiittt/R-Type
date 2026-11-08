/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Arena
*/

#include "blastgrid/Arena.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include "blastgrid/Protocol.hpp"
#include "nlohmann/json.hpp"

using json = nlohmann::json;

namespace {

constexpr const char *ARENA_CHARACTERS = "#.?1234";

void check_keys(json const &root)
{
    if (!root.is_object())
        throw std::runtime_error("the arena must be an object");
    for (auto const &item : root.items()) {
        if (item.key() != "name" && item.key() != "rows" && item.key() != "crate_chance")
            throw std::runtime_error("unknown key \"" + item.key() + "\"");
    }
}

void check_border(blastgrid::arena const &result)
{
    for (int row = 0; row < result.height(); ++row) {
        for (int col = 0; col < result.width(); ++col) {
            bool border = row == 0 || col == 0 || row == result.height() - 1 || col == result.width() - 1;

            if (border && result.rows[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)] != '#')
                throw std::runtime_error("the border must be walls ('#'), row " + std::to_string(row)
                    + " column " + std::to_string(col) + " is not");
        }
    }
}

void read_spawns(blastgrid::arena &result)
{
    std::array<int, blastgrid::ARENA_SPAWNS> found{};

    for (int row = 0; row < result.height(); ++row) {
        for (int col = 0; col < result.width(); ++col) {
            char tile = result.rows[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];

            if (tile < '1' || tile > '4')
                continue;
            auto slot = static_cast<std::size_t>(tile - '1');

            result.spawns[slot] = blastgrid::cell{col, row};
            ++found[slot];
        }
    }
    for (std::size_t slot = 0; slot < found.size(); ++slot) {
        if (found[slot] != 1)
            throw std::runtime_error("spawn '" + std::to_string(slot + 1) + "' must appear exactly once");
    }
}

}

auto blastgrid::arena_loader::parse_arena(std::string const &text) -> arena
{
    json root = json::parse(text, nullptr, false);
    arena result;

    if (root.is_discarded())
        throw std::runtime_error("not valid JSON");
    check_keys(root);
    if (!root.contains("name") || !root.at("name").is_string())
        throw std::runtime_error("\"name\" must be a string");
    result.name = root.at("name").get<std::string>();
    if (root.contains("crate_chance")) {
        if (!root.at("crate_chance").is_number())
            throw std::runtime_error("\"crate_chance\" must be a number");
        result.crate_chance = root.at("crate_chance").get<float>();
        if (!std::isfinite(result.crate_chance) || result.crate_chance < 0.F || result.crate_chance > 1.F)
            throw std::runtime_error("\"crate_chance\" must be between 0 and 1");
    }
    if (!root.contains("rows") || !root.at("rows").is_array())
        throw std::runtime_error("\"rows\" must be an array of strings");
    for (auto const &row : root.at("rows")) {
        if (!row.is_string())
            throw std::runtime_error("\"rows\" must be an array of strings");
        result.rows.push_back(row.get<std::string>());
    }
    if (result.height() < MIN_ARENA_SIZE || result.height() > blastPacket::MAX_GRID_HEIGHT)
        throw std::runtime_error("an arena has " + std::to_string(MIN_ARENA_SIZE) + " to "
            + std::to_string(blastPacket::MAX_GRID_HEIGHT) + " rows");
    if (result.width() < MIN_ARENA_SIZE || result.width() > blastPacket::MAX_GRID_WIDTH)
        throw std::runtime_error("an arena has " + std::to_string(MIN_ARENA_SIZE) + " to "
            + std::to_string(blastPacket::MAX_GRID_WIDTH) + " columns");
    for (std::size_t i = 0; i < result.rows.size(); ++i) {
        std::string const &row = result.rows[i];

        if (static_cast<int>(row.size()) != result.width())
            throw std::runtime_error("row " + std::to_string(i) + " is not as long as the first one");
        if (row.find_first_not_of(ARENA_CHARACTERS) != std::string::npos)
            throw std::runtime_error("row " + std::to_string(i) + " has a character other than "
                + std::string(ARENA_CHARACTERS));
    }
    check_border(result);
    read_spawns(result);
    return result;
}

auto blastgrid::arena_loader::load_arena(std::string const &path) -> arena
{
    std::ifstream ifs(path);

    if (ifs.fail())
        throw std::runtime_error("cannot open " + path);
    std::string const text((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());

    return parse_arena(text);
}

auto blastgrid::arena_loader::load_arenas(std::string const &directory) -> std::vector<arena>
{
    std::vector<std::filesystem::path> files;
    std::vector<arena> arenas;

    if (!std::filesystem::is_directory(directory))
        throw std::runtime_error("no arena directory " + directory);
    for (auto const &entry : std::filesystem::directory_iterator(directory)) {
        if (entry.is_regular_file() && entry.path().extension() == ".json")
            files.push_back(entry.path());
    }
    std::sort(files.begin(), files.end());
    for (auto const &file : files) {
        try {
            arenas.push_back(load_arena(file.string()));
        } catch (const std::exception &e) {
            throw std::runtime_error(file.string() + ": " + e.what());
        }
    }
    if (arenas.empty())
        throw std::runtime_error("no arena (.json file) in " + directory);
    return arenas;
}
