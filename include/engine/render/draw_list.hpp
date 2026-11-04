/*
** EPITECH PROJECT, 2026
** draw_list
** File description:
** contain everything the renderer need to know
*/

#pragma once

#ifndef DRAW_LIST_HPP_
    #define DRAW_LIST_HPP_

    #include <vector>

    #include "engine/ecs/registry.hpp"
    #include "engine/render/render_components.hpp"

    struct draw_item {
        vec2 position;
        component::sprite sprite;
    };

    [[nodiscard]] auto build_draw_list(registry const &registry, float alpha) -> std::vector<draw_item>;

#endif /* !DRAW_LIST_HPP_ */
