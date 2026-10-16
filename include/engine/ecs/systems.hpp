/*
** EPITECH PROJECT, 2026
** systems
** File description:
** reference of the systems
*/

#ifndef SYSTEMS_HPP_
    #define SYSTEMS_HPP_

    #pragma once
    #include "engine/ecs/registry.hpp"
    #include "engine/ecs/sparse_array.hpp"
    #include "components/components.hpp"

    void input_system(registry &,
        sparse_array<component::input_actions> const &,
        sparse_array<component::move_stats> const &,
        sparse_array<component::state> const &,
        sparse_array<component::grounded> const &,
        sparse_array<component::velocity> &);

    void gravity_system(registry &r,
        sparse_array<component::velocity> &,
        sparse_array<component::gravity_scale> const &);

    void position_system(registry &r,
        sparse_array<component::position> &,
        sparse_array<component::velocity> const &);


#endif /* !SYSTEMS_HPP_ */
