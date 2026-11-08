/*
** EPITECH PROJECT, 2026
** registry
** File description:
** implementation of the registry
*/


#include <algorithm>
#include "engine/ecs/registry.hpp"

/* ENTITY
Identifier for entities in the registry. Provides a conversion operator to std::size_t for easy indexing.
*/
entity_t::entity_t(std::size_t index) : _id(index) {}

entity_t::operator std::size_t() const {
    return _id;
}

auto registry::is_alive(entity_t const &ent) const -> bool {
    std::size_t const index = ent;

    return index < _alive.size() && _alive[index];
}

auto registry::spawn_entity() -> entity_t {
    std::size_t index = 0;

    if (!_free_ids.empty()) {
        index = _free_ids.back();
        _free_ids.pop_back();
        _alive[index] = true;
    } else {
        index = _entities_count++;
        _alive.push_back(true);
    }
    return entity_t(index);
}

auto registry::entity_from_index(std::size_t idx) -> entity_t {
    return entity_t(idx);
}

void registry::kill_entity(entity_t const &ent) {
    std::size_t const index = ent;

    if (index >= _alive.size() || !_alive[index]) {
        return;
    }
    _alive[index] = false;
    _free_ids.push_back(index);

    for (auto &deleter : _deleters) {
        deleter(*this, ent);
    }
}

/* COMMANDS LATER
Later commands are used to schedule the addition or removal of components and entities.
This allows for deferred execution of these operations.
*/
void registry::kill_entity_later(entity_t const &ent) {
    _command_list.emplace_back([ent](registry &reg) {
        if (!reg.is_alive(ent)) {
            return;
        }
        reg.kill_entity(ent);
    });
}

void registry::apply_commands() {
    auto pending = std::move(_command_list);

    _command_list.clear();
    for (auto &command : pending) {
        command(*this);
    }
}

void registry::run_systems(float delta) {
    if (_freeze_left > 0.F) {
        _freeze_left = std::max(0.F, _freeze_left - delta);
        _dt = 0.F;
    } else {
        _dt = delta;
    }

    for (auto &system : _systems) {
        system(*this);
        apply_commands();
    }
}

void registry::freeze(float seconds) {
    _freeze_left = std::max(_freeze_left, seconds);
}

auto registry::frozen() const -> bool {
    return _freeze_left > 0.F;
}

void registry::run_render_systems(float interpolation) {
    _alpha = interpolation;

    for (auto &system : _render_systems) {
        system(*this);
        apply_commands();
    }
}

/* GETTERS
Getters for the delta time and alpha values,
which are used in the update and render loops respectively.
*/
auto registry::dt() const -> float {
    return _dt;
}

auto registry::alpha() const -> float {
    return _alpha;
}
