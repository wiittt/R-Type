/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Background
*/

#pragma once

#include <SFML/Graphics.hpp>
#include <array>
#include <vector>
#include "engine/assets/asset_table.hpp"

// far layers scroll slower than near ones, so the scenery has depth
struct LayerInfo {
    const char *asset;
    float speed;  // px/s to the left
};

// from the back to the front, names from the asset table
inline constexpr std::array<LayerInfo, 5> BACKGROUND_LAYERS = {{
    {"bg_sky", 0.f},
    {"bg_stars", 4.f},
    {"bg_mountains_far", 10.f},
    {"bg_clouds", 18.f},
    {"bg_mountains_near", 28.f},
}};

// animated scenery behind every screen, a missing layer is skipped
class Background {
public:
    void load(const engine::asset_table &assets);

    // scrolls with the time and not the frames, so the speed is the same on every computer
    void draw(sf::RenderWindow &window) const;

private:
    struct Layer {
        sf::Texture texture;
        float speed;
    };

    std::vector<Layer> _layers;
    sf::Clock _clock;
};