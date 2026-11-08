/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** HandleBombs
*/

#include <array>
#include <vector>
#include "blastgrid/BlastServer.hpp"
#include "engine/components/components.hpp"
#include "engine/ecs/zipper_iterator.hpp"

namespace blastgrid {

using blastPacket::Direction;

void BlastServer::placeBomb(Player &player)
{
    cell spot = currentCell(player);

    if (bombAt(spot) || activeBombs(player.slot) >= player.bombs)
        return;
    entity_t bomb = _registry.spawn_entity();

    _registry.add_component(bomb, cell{spot});
    _registry.add_component(bomb, fuse{BOMB_FUSE, player.range, player.slot});
}

std::optional<std::size_t> BlastServer::bombAt(cell spot)
{
    for (auto &&[id, place, bomb] : indexed_zipper(_registry.get_components<cell>(), _registry.get_components<fuse>())) {
        if (place == spot)
            return id;
    }
    return std::nullopt;
}

std::optional<std::size_t> BlastServer::flameAt(cell spot)
{
    for (auto &&[id, place, fire] : indexed_zipper(_registry.get_components<cell>(), _registry.get_components<flame>())) {
        if (place == spot)
            return id;
    }
    return std::nullopt;
}

int BlastServer::activeBombs(uint8_t slot)
{
    int count = 0;

    for (auto &&[bomb] : zipper(_registry.get_components<fuse>())) {
        if (bomb.owner == slot)
            ++count;
    }
    return count;
}

void BlastServer::resolveExplosions()
{
    for (;;) {
        std::vector<std::size_t> ready;

        for (auto &&[id, bomb] : indexed_zipper(_registry.get_components<fuse>())) {
            if (bomb.time_left <= 0.F)
                ready.push_back(id);
        }
        if (ready.empty())
            return;
        for (std::size_t id : ready)
            explode(id);
    }
}

void BlastServer::explode(std::size_t bomb)
{
    auto &fuses = _registry.get_components<fuse>();
    board &grid = _registry.get_resource<board>();
    cell center = *_registry.get_components<cell>()[bomb];
    int range = fuses[bomb]->range;

    _registry.kill_entity(registry::entity_from_index(bomb));
    burn(center);
    for (Direction direction : {Direction::UP, Direction::DOWN, Direction::LEFT, Direction::RIGHT}) {
        cell spot = center;

        for (int step = 0; step < range; ++step) {
            spot = neighbour(spot, direction);
            if (!grid.inside(spot) || grid.at(spot) == tile_kind::wall)
                break;
            if (grid.at(spot) == tile_kind::crate) {
                grid.at(spot) = crateLeftover();
                burn(spot);
                break;
            }
            std::optional<std::size_t> other = bombAt(spot);

            if (other) {
                fuses[*other]->time_left = 0.F;
                burn(spot);
                break;
            }
            if (grid.at(spot) != tile_kind::floor) {
                grid.at(spot) = tile_kind::floor;
                burn(spot);
                break;
            }
            burn(spot);
        }
    }
}

void BlastServer::burn(cell spot)
{
    std::optional<std::size_t> existing = flameAt(spot);

    if (existing) {
        _registry.get_components<component::lifetime>()[*existing]->live_time = FLAME_TIME;
        return;
    }
    entity_t fire = _registry.spawn_entity();

    _registry.add_component(fire, cell{spot});
    _registry.add_component(fire, flame{});
    _registry.add_component(fire, component::lifetime{FLAME_TIME});
}

tile_kind BlastServer::crateLeftover()
{
    static const std::array<tile_kind, 3> powerUps = {tile_kind::bomb_up, tile_kind::fire_up, tile_kind::speed_up};
    std::uniform_real_distribution<float> chance(0.F, 1.F);
    std::uniform_int_distribution<std::size_t> pick(0, powerUps.size() - 1);

    if (chance(_random) >= POWER_UP_CHANCE)
        return tile_kind::floor;
    return powerUps[pick(_random)];
}

void BlastServer::clearBombsAndFlames()
{
    std::vector<std::size_t> pieces;

    for (auto &&[id, bomb] : indexed_zipper(_registry.get_components<fuse>()))
        pieces.push_back(id);
    for (auto &&[id, fire] : indexed_zipper(_registry.get_components<flame>()))
        pieces.push_back(id);
    for (std::size_t id : pieces)
        _registry.kill_entity(registry::entity_from_index(id));
}

}
