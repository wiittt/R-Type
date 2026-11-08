/*
** EPITECH PROJECT, 2026
** render_components
** File description:
** all the necessary components for the renderer
*/

#pragma once

#ifndef RENDER_COMPONENTS_HPP_
    #define RENDER_COMPONENTS_HPP_

    #include "engine/math/vec2.hpp"
    #include <cstdint>

namespace component {

    constexpr std::uint32_t DEFAULT_TEXTURE_ID = 0; // id of the default texture in the texture manager
    constexpr vec2 DEFAULT_DISPLAY_SIZE = {0, 0}; // default size of the sprite on the screen
    constexpr int DEFAULT_LAYER = 0; // default layer index for rendering order
    
    constexpr std::uint8_t DEFAULT_COLOR_R = 255; // default color modulation
    constexpr std::uint8_t DEFAULT_COLOR_G = 255; // default color modulation
    constexpr std::uint8_t DEFAULT_COLOR_B = 255; // default color modulation
    constexpr std::uint8_t DEFAULT_COLOR_A = 255; // default color modulation

    struct colors{
        std::uint8_t r;
        std::uint8_t g;
        std::uint8_t b;
        std::uint8_t a;
    };

    struct sprite {
        std::uint32_t texture_id = DEFAULT_TEXTURE_ID; // id of the texture in the texture manager
        struct source_rect {
            vec2 top_left = {0, 0}; // top-left corner of the source rectangle
            vec2 size = {0, 0}; // size of the source rectangle
        } source; // source rectangle in the texture
        vec2 display_size = DEFAULT_DISPLAY_SIZE; // size of the sprite on the screen
        colors color = {.r=DEFAULT_COLOR_R, .g=DEFAULT_COLOR_G, .b=DEFAULT_COLOR_B, .a=DEFAULT_COLOR_A}; // color modulation
        int  layer = DEFAULT_LAYER; // layer index for rendering order
        bool visible = true; // visibility flag
    };

    struct previous_position {
        vec2 p = {0, 0};
        bool initialized = false; // false: not snapshotted yet, draw at raw position
    };

}
#endif /* !RENDER_COMPONENTS_HPP_ */
