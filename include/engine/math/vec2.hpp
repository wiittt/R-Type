/*
** EPITECH PROJECT, 2026
** vec2
** File description:
** a vector handling class
*/

#ifndef VEC2_HPP_
    #define VEC2_HPP_

    #pragma once

    struct vec2 {
        float x = 0.f;
        float y = 0.f;

        constexpr vec2() = default;
        constexpr vec2(float nx, float ny) : x(nx), y(ny) {}

        constexpr vec2 operator+(vec2 o) const { return {x + o.x, y + o.y}; }
        constexpr vec2 operator-(vec2 o) const { return {x - o.x, y - o.y}; }
        constexpr vec2 operator*(float k) const { return {x * k, y * k}; }
        constexpr vec2 &operator+=(vec2 o) { x += o.x; y += o.y; return *this; }
        
        constexpr bool operator==(vec2 o) const { return x == o.x && y == o.y; }
        constexpr bool operator!=(vec2 o) const { return !(*this == o); }
    };

#endif /* !VEC2_HPP_ */
