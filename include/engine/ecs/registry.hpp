/*
** EPITECH PROJECT, 2026
** registry
** File description:
** stock the components
*/

#pragma once

#include <any>
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <typeindex>
#include <typeinfo>
#include <unordered_map>
#include <utility>
#include <vector>
#include "sparse_array.hpp"

class entity_t {
    public:
        [[nodiscard]] operator std::size_t() const { return _id; }
        friend class registry;

    private:
        explicit entity_t(std::size_t index) : _id(index) {}
        std::size_t _id;
};

class registry {
    public:
        [[nodiscard]] auto is_alive(entity_t const &ent) const -> bool {
            std::size_t const index = ent;

            return index < _alive.size() && _alive[index];
        }

        auto spawn_entity() -> entity_t {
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

        static auto entity_from_index(std::size_t idx) -> entity_t { return entity_t(idx); }

        void kill_entity(entity_t const &ent) {
            std::size_t const index = ent;

            if (index >= _alive.size() || !_alive[index]) {
                return;
            }
            for (auto &deleter : _deleters) {
                deleter(*this, ent);
            }
            _alive[index] = false;
            _free_ids.push_back(index);
        }

        template <typename Component>
        auto add_component(entity_t const &target, Component &&comp) -> auto & {
            using comp_t = std::decay_t<Component>;

            return get_components<comp_t>().insert_at(target, std::forward<Component>(comp));
        }

        template <typename Component, typename... Params>
        auto emplace_component(entity_t const &target, Params &&...params)
            -> typename sparse_array<Component>::reference_type {
            return get_components<Component>().emplace_at(target, std::forward<Params>(params)...);
        }

        template <typename Component>
        void remove_component(entity_t const &from) {
            get_components<Component>().erase(from);
        }

        template <class Component>
        auto register_component() -> sparse_array<Component> & {
            auto type_idx = std::type_index(typeid(Component));
            auto found = _components_arrays.find(type_idx);

            if (found != _components_arrays.end()) {
                return std::any_cast<sparse_array<Component> &>(found->second);
            }
            _components_arrays.emplace(type_idx, sparse_array<Component>());
            _deleters.emplace_back([](registry &reg, entity_t const &ent) {
                reg.get_components<Component>().erase(ent);
            });
            return get_components<Component>();
        }

        template <class Component>
        auto get_components() -> sparse_array<Component> & {
            return std::any_cast<sparse_array<Component> &>(find_array<Component>());
        }

        template <class Component>
        auto get_components() const -> sparse_array<Component> const & {
            return std::any_cast<sparse_array<Component> const &>(find_array<Component>());
        }

        template <typename Component>
        void add_component_later(entity_t const &target, Component &&comp) {
            using comp_t = std::decay_t<Component>;

            _command_list.emplace_back(
                [target, value = comp_t(std::forward<Component>(comp))](registry &reg) mutable {
                    if (!reg.is_alive(target)) {
                        return;
                    }
                    reg.add_component(target, std::move(value));
                });
        }

        template <typename Component>
        void remove_component_later(entity_t const &from) {
            _command_list.emplace_back([from](registry &reg) {
                if (!reg.is_alive(from)) {
                    return;
                }
                reg.remove_component<Component>(from);
            });
        }

        void kill_entity_later(entity_t const &ent) {
            _command_list.emplace_back([ent](registry &reg) {
                reg.kill_entity(ent);
            });
        }

        template <class... Components, typename Function>
        void add_system(Function &&func) {
            _systems.push_back(make_system<Components...>(std::forward<Function>(func)));
        }

        template <class... Components, typename Function>
        void add_render_system(Function &&func) {
            _render_systems.push_back(make_system<Components...>(std::forward<Function>(func)));
        }

        void apply_commands() {
            auto pending = std::move(_command_list);

            _command_list.clear();
            for (auto &command : pending) {
                command(*this);
            }
        }

        void run_systems(float delta) {
            _dt = delta;

            for (auto &system : _systems) {
                system(*this);
                apply_commands();
            }
        }

        void run_render_systems(float interpolation) {
            _alpha = interpolation;

            for (auto &system : _render_systems) {
                system(*this);
                apply_commands();
            }
        }

        [[nodiscard]] auto dt() const -> float { return _dt; }
        [[nodiscard]] auto alpha() const -> float { return _alpha; }

    private:
        template <class... Components, typename Function>
        static auto make_system(Function &&func) -> std::function<void(registry &)> {
            return [func = std::forward<Function>(func)](registry &reg) mutable {
                func(reg, reg.get_components<Components>()...);
            };
        }

        template <class Component>
        auto find_array() -> std::any & {
            auto found = _components_arrays.find(std::type_index(typeid(Component)));

            if (found == _components_arrays.end()) {
                throw std::out_of_range(std::string("component not registered: ")
                    + typeid(Component).name());
            }
            return found->second;
        }

        template <class Component>
        auto find_array() const -> std::any const & {
            auto found = _components_arrays.find(std::type_index(typeid(Component)));

            if (found == _components_arrays.end()) {
                throw std::out_of_range(std::string("component not registered: ")
                    + typeid(Component).name());
            }
            return found->second;
        }

        std::unordered_map<std::type_index, std::any> _components_arrays;
        std::size_t _entities_count = 0;
        std::vector<std::size_t> _free_ids;
        std::vector<bool> _alive;
        std::vector<std::function<void(registry &, entity_t const &)>> _deleters;
        std::vector<std::function<void(registry &)>> _systems;
        std::vector<std::function<void(registry &)>> _render_systems;
        std::vector<std::function<void(registry &)>> _command_list;
        float _dt = 0.F;
        float _alpha = 0.F;
};
