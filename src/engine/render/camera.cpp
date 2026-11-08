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

    void add_shake(shake_state &state, float amount)
    {
        state.trauma = std::clamp(state.trauma + amount, 0.F, 1.F);
    }

    void update_shake(shake_state &state, shake_config const &config, float delta_time)
    {
        state.time += std::max(delta_time, 0.F);
        state.trauma = std::max(0.F, state.trauma - (config.decay * std::max(delta_time, 0.F)));
    }

    auto shake_offset(shake_state const &state, shake_config const &config, camera const &view) -> vec2
    {
        if (state.trauma <= 0.F) {
            return {};
        }
        float const time = state.time * config.frequency;
        float const amplitude = config.max_offset * state.trauma * state.trauma
            * (view.size.x / std::max(config.reference_width, 1.F));
        //? Deux sommes de sinus à fréquences incommensurables : bruit lisse sans rand()
        float const noise_x = (std::sin(time) + std::sin((time * 1.7F) + 1.3F)) * 0.5F;
        float const noise_y = (std::sin((time * 1.3F) + 2.1F) + std::sin((time * 2.3F) + 0.7F)) * 0.5F;

        return {noise_x * amplitude, noise_y * amplitude};
    }

    auto update_camera(camera const &current, camera const &target,
        float follow_speed, float delta_time) -> camera
    {
        float const alpha = 1.F - std::exp(-follow_speed * std::max(delta_time, 0.F));
        return camera{.center=current.center + ((target.center - current.center) * alpha),
            .size=current.size + ((target.size - current.size) * alpha)};
    }
}
