/*
** EPITECH PROJECT, 2026
** aabb
** File description:
** axis-aligned bounding box helpers
*/

#ifndef AABB_HPP_
    #define AABB_HPP_

    #pragma once
    #include "engine/math/vec2.hpp"

    //? Rectangle aligné sur les axes, en coordonnées monde (px, axe Y vers le bas).
    struct aabb {
        float left;
        float top;
        float right;
        float bottom;
    };

    struct aabb_config {
        vec2 pos;
        vec2 offset;
        vec2 size;
    };

    //? Rectangle d'un corps : position (coin haut-gauche) + décalage, de taille 'size'.
    constexpr auto make_aabb(aabb_config const &cfg = {}) -> aabb
    {
        return {.left=cfg.pos.x + cfg.offset.x, .top=cfg.pos.y + cfg.offset.y,
            .right=cfg.pos.x + cfg.offset.x + cfg.size.x, .bottom=cfg.pos.y + cfg.offset.y + cfg.size.y};
    }

    //? Inégalités STRICTES : deux rectangles qui se touchent seulement par un bord ne se
    //? chevauchent pas. Evite la collision permanente d'une entité au sol.
    constexpr auto overlaps(aabb const &lhs, aabb const &rhs) -> bool
    {
        return lhs.left < rhs.right && lhs.right > rhs.left
            && lhs.top < rhs.bottom && lhs.bottom > rhs.top;
    }

#endif /* !AABB_HPP_ */
