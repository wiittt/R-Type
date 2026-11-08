/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Systems
*/

#ifndef BLASTGRID_SYSTEMS_HPP_
#define BLASTGRID_SYSTEMS_HPP_

#include "blastgrid/Components.hpp"
#include "engine/ecs/registry.hpp"
#include "engine/ecs/sparse_array.hpp"

namespace blastgrid {

void mover_system(registry &reg, sparse_array<mover> &movers);
void fuse_system(registry &reg, sparse_array<fuse> &fuses);

void register_components(registry &reg);
void register_systems(registry &reg);

}

#endif
