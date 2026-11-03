/*
** EPITECH PROJECT, 2026
** timer
** File description:
** fixed timestep implementation
*/

#include "engine/ecs/timer.hpp"

#include <algorithm>
#include <thread>

/* CONSTRUCTORS / STATE */
fixed_timestep::fixed_timestep(tick_rate rate, max_steps steps)
    : _dt(1.0 / rate.value), _max_steps(steps.value), _last(clock::now()) {}

/* FRAME ADVANCEMENT */
auto fixed_timestep::advance() -> int {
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

/* ACCESSORS */
auto fixed_timestep::dt() const -> double {
    return _dt;
}

auto fixed_timestep::alpha() const -> double {
    return _acc / _dt;
}

/* SYNCHRONIZATION */
void fixed_timestep::sleep() const {
    double remaining = _dt - _acc - std::chrono::duration<double>(clock::now() - _last).count();

    if (remaining > 0.0) {
        std::this_thread::sleep_for(std::chrono::duration<double>(remaining));
    }
}
