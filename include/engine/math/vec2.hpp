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
        float x = 0.F;
        float y = 0.F;

        constexpr vec2() = default;
        constexpr vec2(float x_val, float y_val) : x(x_val), y(y_val) {}

        constexpr auto operator+(vec2 rhs) const -> vec2 { return {x + rhs.x, y + rhs.y}; }
        constexpr auto operator-(vec2 rhs) const -> vec2 { return {x - rhs.x, y - rhs.y}; }
        constexpr auto operator*(float scalar) const -> vec2 { return {x * scalar, y * scalar}; }
        constexpr auto operator/(float scalar) const -> vec2 { return {x / scalar, y / scalar}; }
        constexpr auto operator-() const -> vec2 { return {-x, -y}; }
        constexpr auto operator+=(vec2 rhs) -> vec2 & { x += rhs.x; y += rhs.y; return *this; }
        constexpr auto operator-=(vec2 rhs) -> vec2 & { x -= rhs.x; y -= rhs.y; return *this; }
        constexpr auto operator*=(float scalar) -> vec2 & { x *= scalar; y *= scalar; return *this; }
        constexpr auto operator/=(float scalar) -> vec2 & { x /= scalar; y /= scalar; return *this; }

        constexpr auto operator==(vec2 rhs) const -> bool { return x == rhs.x && y == rhs.y; }
        constexpr auto operator!=(vec2 rhs) const -> bool { return !(*this == rhs); }
    };

#endif /* !VEC2_HPP_ */
