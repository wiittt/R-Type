/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** HandleWorld
*/

#include <algorithm>
#include <array>
#include <iostream>
#include <utility>
#include "blastgrid/BlastServer.hpp"

namespace blastgrid {

using blastPacket::Direction;
using blastPacket::Phase;

void BlastServer::buildArena(std::size_t index, bool withCrates)
{
    const arena &layout = _arenas.at(index);
    std::uniform_real_distribution<float> chance(0.F, 1.F);
    board grid;

    grid.width = layout.width();
    grid.height = layout.height();
    for (const std::string &row : layout.rows) {
        for (char tile : row) {
            if (tile == '#')
                grid.tiles.push_back(tile_kind::wall);
            else if (tile == '?' && withCrates && chance(_random) < layout.crate_chance)
                grid.tiles.push_back(tile_kind::crate);
            else
                grid.tiles.push_back(tile_kind::floor);
        }
    }
    _arenaIndex = index;
    _registry.set_resource<board>(std::move(grid));
}

std::size_t BlastServer::spawnPlayer(uint8_t slot)
{
    entity_t character = _registry.spawn_entity();
    cell spawn = _arenas.at(_arenaIndex).spawns.at(slot);

    _registry.add_component(character, mover{spawn, spawn, 0.F, static_cast<float>(START_SPEED)});
    return character;
}

void BlastServer::placeAtSpawn(Player &player)
{
    cell spawn = _arenas.at(_arenaIndex).spawns.at(player.slot);

    *_registry.get_components<mover>()[player.entity] = mover{spawn, spawn, 0.F, static_cast<float>(player.speed)};
}

cell BlastServer::neighbour(cell spot, Direction direction)
{
    switch (direction) {
        case Direction::UP:
            return cell{spot.col, spot.row - 1};
        case Direction::DOWN:
            return cell{spot.col, spot.row + 1};
        case Direction::LEFT:
            return cell{spot.col - 1, spot.row};
        case Direction::RIGHT:
            return cell{spot.col + 1, spot.row};
    }
    return spot;
}

void BlastServer::applyInputs()
{
    static const std::array<std::pair<uint8_t, Direction>, 4> directions = {{
        {blastPacket::Button::UP, Direction::UP},
        {blastPacket::Button::DOWN, Direction::DOWN},
        {blastPacket::Button::LEFT, Direction::LEFT},
        {blastPacket::Button::RIGHT, Direction::RIGHT},
    }};
    auto &movers = _registry.get_components<mover>();

    for (auto &entry : _players) {
        Player &player = entry.second;

        if (!player.alive)
            continue;
        mover &move = *movers[player.entity];

        move.speed = static_cast<float>(player.speed);
        if (move.idle()) {
            for (auto [button, direction] : directions) {
                if ((player.buttons & button) == 0)
                    continue;
                cell target = neighbour(move.from, direction);

                player.facing = direction;
                if (walkable(target)) {
                    move.to = target;
                    move.progress = 0.F;
                }
                break;
            }
        }
        bool bomb = (player.buttons & blastPacket::Button::BOMB) != 0;

        if (bomb && !player.bombHeld && _phase == Phase::PLAYING)
            placeBomb(player);
        player.bombHeld = bomb;
    }
}

bool BlastServer::walkable(cell spot)
{
    const board &grid = _registry.get_resource<board>();

    if (!grid.inside(spot))
        return false;
    tile_kind kind = grid.at(spot);

    return kind != tile_kind::wall && kind != tile_kind::crate && !bombAt(spot);
}

cell BlastServer::currentCell(const Player &player)
{
    return _registry.get_components<mover>()[player.entity]->current();
}

void BlastServer::handlePickups()
{
    board &grid = _registry.get_resource<board>();

    for (auto &entry : _players) {
        Player &player = entry.second;

        if (!player.alive)
            continue;
        tile_kind &kind = grid.at(currentCell(player));

        if (kind == tile_kind::bomb_up)
            player.bombs = std::min(player.bombs + 1, MAX_BOMBS);
        else if (kind == tile_kind::fire_up)
            player.range = std::min(player.range + 1, MAX_RANGE);
        else if (kind == tile_kind::speed_up)
            player.speed = std::min(player.speed + 1, MAX_SPEED);
        else
            continue;
        kind = tile_kind::floor;
    }
}

void BlastServer::handleDeaths()
{
    for (auto &entry : _players) {
        Player &player = entry.second;

        if (!player.alive || !flameAt(currentCell(player)))
            continue;
        player.alive = false;
        std::cout << "Player " << player.slot + 1 << " was caught in a blast\n";
    }
}

}
