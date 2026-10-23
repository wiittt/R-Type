/*
** EPITECH PROJECT, 2026
** timer
** File description:
** fixed timestep handler declaration
*/

#pragma once

#include <chrono>

class fixed_timestep {
    public:
        static constexpr double MAX_FRAME_TIME = 0.25;
        static constexpr double DEFAULT_TICK_RATE = 60.0;
        static constexpr int DEFAULT_MAX_STEPS = 5;
        using clock = std::chrono::steady_clock;

        struct tick_rate { double value; };
        struct max_steps { int value; };

        explicit fixed_timestep(tick_rate rate = {DEFAULT_TICK_RATE},
            max_steps steps = {DEFAULT_MAX_STEPS});

        auto advance() -> int;

        [[nodiscard]] auto dt() const -> double;
        [[nodiscard]] auto alpha() const -> double;

        void sleep() const;

    private:
        double _dt;
        int _max_steps;
        double _acc = 0.0;
        clock::time_point _last;
};
