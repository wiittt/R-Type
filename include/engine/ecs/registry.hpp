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
        operator std::size_t() const { return _id; }
        friend class registry;

    private:
        explicit entity_t(std::size_t id) : _id(id) {}
        std::size_t _id;
};

class registry {
    public:
        bool is_alive(entity_t const &e) const {
            std::size_t id = e;
            return id < _alive.size() && _alive[id];
        }

        entity_t spawn_entity() {
            std::size_t id;

            if (!_free_ids.empty()) {
                id = _free_ids.back();
                _free_ids.pop_back();
            } else {
                id = _entities_count++;
                _alive.push_back(false);
            }
            _alive[id] = true;
            return entity_t(id);
        }

        entity_t entity_from_index(std::size_t idx) { return entity_t(idx); }

        void kill_entity(entity_t const &e) {
            std::size_t id = e;
            if (id >= _alive.size() || !_alive[id])
                return;
            for (auto &deleter : _deleters)
                deleter(*this, e);
            _alive[id] = false;
            _free_ids.push_back(id);
        }

        template <typename Component>
        auto &add_component(entity_t const &to, Component &&c) {
            using T = std::decay_t<Component>;

            return get_components<T>().insert_at(to, std::forward<Component>(c));
        }

        template <typename Component, typename... Params>
        typename sparse_array<Component>::reference_type
        emplace_component(entity_t const &to, Params &&...p) {
            return get_components<Component>().emplace_at(to, std::forward<Params>(p)...);
        }

        template <typename Component>
        void remove_component(entity_t const &from) {
            get_components<Component>().erase(from);
        }

        template <class Component>
        sparse_array<Component> &register_component() {
            auto idx = std::type_index(typeid(Component));
            auto it = components_arrays.find(idx);
            if (it != components_arrays.end())
                return std::any_cast<sparse_array<Component> &>(it->second);

            components_arrays.emplace(idx, sparse_array<Component>());
            _deleters.push_back([](registry &r, entity_t const &e) {
                r.get_components<Component>().erase(e);
            });
            return get_components<Component>();
        }

        template <class Component>
        sparse_array<Component> &get_components() {
            return std::any_cast<sparse_array<Component> &>(find_array<Component>());
        }

        template <class Component>
        sparse_array<Component> const &get_components() const {
            return std::any_cast<sparse_array<Component> const &>(find_array<Component>());
        }

        template <typename Component>
        void add_component_later(entity_t const &to, Component &&c) {
            using T = std::decay_t<Component>;

            _command_list.push_back(
                [to, value = T(std::forward<Component>(c))](registry &r) mutable {
                    if (!r.is_alive(to))
                        return;
                    r.add_component(to, std::move(value));
                });
        }

        template <typename Component>
        void remove_component_later(entity_t const &from) {
            _command_list.push_back(
                [from](registry& r) {
                    if (!r.is_alive(from))
                        return;
                    r.remove_component<Component>(from);
                });
        }

        void kill_entity_later(entity_t const &e) {
            _command_list.push_back(
                [e](registry& r) {
                    r.kill_entity(e);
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
            auto tmp = std::move(_command_list);

            _command_list.clear();
            for (auto &it : tmp) {
                it(*this);
            }
        }

        void run_systems(float dt) {
            _dt = dt;

            for (auto &it : _systems) {
                it(*this);
                apply_commands();
            }
        }

        void run_render_systems(float alpha) {
            _alpha = alpha;

            for (auto &it : _render_systems) {
                it(*this);
                apply_commands();
            }
        }

        float dt() const { return _dt; }
        float alpha() const { return _alpha; }

    private:
        template <class... Components, typename Function>
        static std::function<void(registry &)> make_system(Function &&func) {
            return [func = std::forward<Function>(func)](registry &r) mutable {
                func(r, r.get_components<Components>()...);
            };
        }

        template <class Component>
        std::any &find_array() {
            auto it = components_arrays.find(std::type_index(typeid(Component)));
            if (it == components_arrays.end())
                throw std::out_of_range(std::string("component not registered: ")
                    + typeid(Component).name());
            return it->second;
        }

        template <class Component>
        std::any const &find_array() const {
            auto it = components_arrays.find(std::type_index(typeid(Component)));
            if (it == components_arrays.end())
                throw std::out_of_range(std::string("component not registered: ")
                    + typeid(Component).name());
            return it->second;
        }

        std::unordered_map<std::type_index, std::any> components_arrays;
        std::size_t _entities_count = 0;
        std::vector<std::size_t> _free_ids;
        std::vector<bool> _alive;
        std::vector<std::function<void(registry &, entity_t const &)>> _deleters;
        std::vector<std::function<void(registry &)>> _systems;
        std::vector<std::function<void(registry &)>> _render_systems;
        std::vector<std::function<void(registry& r)>> _command_list;
        float _dt = 0.f;
        float _alpha = 0.f;
};
