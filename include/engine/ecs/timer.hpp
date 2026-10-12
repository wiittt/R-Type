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
        using clock = std::chrono::steady_clock;

        explicit fixed_timestep(double tick_rate = 60.0, int max_steps_per_frame = 5)
            : _dt(1.0 / tick_rate), _max_steps(max_steps_per_frame), _last(clock::now()) {}

        int advance() {
            int steps = 0;
            auto now = clock::now();
            double frame = std::chrono::duration<double>(now - _last).count();

            _last = now;
            _acc += std::min(frame, 0.25);
            while (_acc >= _dt && steps < _max_steps) {
                _acc -= _dt;
                ++steps;
            }
            if (steps == _max_steps)
                _acc = 0.0;
            return steps;
        }

        double dt() const { return _dt; }
        double alpha() const { return _acc / _dt; }

        void sleep() const {
            double remaining = _dt - _acc - std::chrono::duration<double>(clock::now() - _last).count();

            if (remaining > 0.0)
                std::this_thread::sleep_for(std::chrono::duration<double>(remaining));
        }

    private:
        double _dt;
        int _max_steps;
        double _acc = 0.0;
        clock::time_point _last;
};
