/*
** EPITECH PROJECT, 2026
** draw_list
** File description:
** build and sort the render list for sprites
*/

#include <algorithm>

#include "engine/ecs/zipper_iterator.hpp"
#include "engine/render/draw_list.hpp"
#include "engine/components/components.hpp"

auto build_draw_list(registry const &registry, float alpha) -> std::vector<draw_item>
{
    std::vector<draw_item> draw_items;
    auto const &positions = registry.get_components<component::position>();
    auto const &sprites = registry.get_components<component::sprite>();
    auto const &previous_positions = registry.get_components<component::previous_position>();

    for (auto &&[idx, pos, sprite] : indexed_zipper(positions, sprites)) {
        if (!sprite.visible) {
            continue;
        }

        vec2 screen_position = pos.p;
        if (idx < previous_positions.size() && previous_positions[idx]
            && previous_positions[idx]->initialized) {
            auto const &prev_pos = previous_positions[idx];
            screen_position = prev_pos->p + (pos.p - prev_pos->p) * alpha;
        }

        draw_items.push_back({
            .position = screen_position,
            .sprite = sprite,
        });
    }

    std::ranges::stable_sort(draw_items,
        [](draw_item const &lhs, draw_item const &rhs) -> bool {
            return lhs.sprite.layer < rhs.sprite.layer;
        });

    return draw_items;
}
