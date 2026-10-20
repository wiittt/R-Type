/*
** EPITECH PROJECT, 2026
** timer
** File description:
** an independant tick handler
*/

#pragma once

#include <algorithm>
#include <chrono>
#include <thread>

class fixed_timestep {
    public:
        static constexpr double MAX_FRAME_TIME = 0.25;
        static constexpr double DEFAULT_TICK_RATE = 60.0;
        static constexpr int DEFAULT_MAX_STEPS = 5;
        using clock = std::chrono::steady_clock;

        struct tick_rate { double value; };
        struct max_steps { int value; };

        explicit fixed_timestep(tick_rate rate = {DEFAULT_TICK_RATE},
            max_steps steps = {DEFAULT_MAX_STEPS})
            : _dt(1.0 / rate.value), _max_steps(steps.value), _last(clock::now()) {}

        auto advance() -> int {
            int steps = 0;
            auto now = clock::now();
            double frame = std::chrono::duration<double>(now - _last).count();

            _last = now;
            _acc += std::min(frame, MAX_FRAME_TIME);
            while (_acc >= _dt && steps < _max_steps) {
                _acc -= _dt;
                ++steps;
            }
            if (steps == _max_steps) {
                _acc = 0.0;
            }
            return steps;
        }

        [[nodiscard]] auto dt() const -> double { return _dt; }
        [[nodiscard]] auto alpha() const -> double { return _acc / _dt; }

        void sleep() const {
            double remaining = _dt - _acc - std::chrono::duration<double>(clock::now() - _last).count();

            if (remaining > 0.0) {
                std::this_thread::sleep_for(std::chrono::duration<double>(remaining));
            }
        }

    private:
        double _dt;
        int _max_steps;
        double _acc = 0.0;
        clock::time_point _last;
};
