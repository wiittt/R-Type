/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Systems
*/

#include "blastgrid/Systems.hpp"
#include "engine/components/components.hpp"
#include "engine/ecs/systems.hpp"
#include "engine/ecs/zipper_iterator.hpp"

namespace blastgrid {

void mover_system(registry &reg, sparse_array<mover> &movers)
{
    for (auto &&[move] : zipper(movers)) {
        if (move.idle())
            continue;
        move.progress += move.speed * reg.dt();
        if (move.progress >= 1.F) {
            move.from = move.to;
            move.progress = 0.F;
        }
    }
}

void fuse_system(registry &reg, sparse_array<fuse> &fuses)
{
    for (auto &&[bomb] : zipper(fuses))
        bomb.time_left -= reg.dt();
}

void register_components(registry &reg)
{
    register_engine_components(reg);
    reg.register_component<cell>();
    reg.register_component<mover>();
    reg.register_component<fuse>();
    reg.register_component<flame>();
}

void register_systems(registry &reg)
{
    reg.add_system<mover>(mover_system);
    reg.add_system<fuse>(fuse_system);
    reg.add_system<component::lifetime>(lifetime_system);
}

}
