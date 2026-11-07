/*
** EPITECH PROJECT, 2026
** camera
** File description:
** dynamic camera (pure maths, no SFML)
*/

#include "engine/render/camera.hpp"
#include <algorithm>
#include <cmath>

namespace engine {

    auto target_camera(std::vector<aabb> const &targets, camera_config const &config)
        -> std::optional<camera>
    {
        if (targets.empty()) {
            return std::nullopt;
        }
        vec2 low = targets.front().min;
        vec2 high = targets.front().max;
        for (auto const &box : targets) {
            low = {std::min(low.x, box.min.x), std::min(low.y, box.min.y)};
            high = {std::max(high.x, box.max.x), std::max(high.y, box.max.y)};
        }
        float const wanted_w = (high.x - low.x) + (2.F * config.margin);
        float const wanted_h = (high.y - low.y) + (2.F * config.margin);
        //? Largeur qui contient la boîte dans les deux axes à ratio fixe, puis bornée.
        float const width = std::clamp(std::max(wanted_w, wanted_h * config.aspect),
            config.min_width, config.max_width);
        return camera{.center=(low + high) * 0.5F, .size={width, width / config.aspect}};
    }

    auto update_camera(camera const &current, camera const &target,
        float follow_speed, float delta_time) -> camera
    {
        float const alpha = 1.F - std::exp(-follow_speed * std::max(delta_time, 0.F));
        return camera{.center=current.center + ((target.center - current.center) * alpha),
            .size=current.size + ((target.size - current.size) * alpha)};
    }
}
