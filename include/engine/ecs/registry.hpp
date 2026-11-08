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
#include <type_traits>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

#include "resources.hpp"
#include "sparse_array.hpp"

class entity_t {
    public:
        [[nodiscard]] operator std::size_t() const;
        friend class registry;

    private:
        explicit entity_t(std::size_t index);
        std::size_t _id;
};

class registry {
    public:
        [[nodiscard]] auto is_alive(entity_t const &ent) const -> bool;

        auto spawn_entity() -> entity_t;

        static auto entity_from_index(std::size_t idx) -> entity_t;

        void kill_entity(entity_t const &ent);

        void kill_entity_later(entity_t const &ent);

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
            _command_list.emplace_back([target, comp = std::forward<Component>(comp)](registry &reg) mutable -> auto {
                if (!reg.is_alive(target)) {
                    return;
                }
                reg.add_component(target, std::move(comp));
            });
        }

        template <typename Component>
        void remove_component_later(entity_t const &from) {
            _command_list.emplace_back([from](registry &reg) -> auto {
                if (!reg.is_alive(from)) {
                    return;
                }
                reg.remove_component<Component>(from);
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

        void apply_commands();

        //? Un tick : dt() = delta, ou 0 pendant un gel (freeze). Les systèmes tournent quand même
        //? (entrées, rapports de touches) mais rien ne bouge ni ne décompte : c'est le hitstop.
        void run_systems(float delta);

        //? Gèle la simulation 'seconds' secondes (hitstop). Plusieurs appels : garde le plus long.
        void freeze(float seconds);
        [[nodiscard]] auto frozen() const -> bool;

        void run_render_systems(float interpolation);

        [[nodiscard]] auto dt() const -> float;
        [[nodiscard]] auto alpha() const -> float;

        template <typename T, typename... Args>
        auto set_resource(Args &&...args) -> T & {
            return _resources.set_resource<T>(std::forward<Args>(args)...);
        }

        template <typename T>
        auto get_resource() -> T & {
            return _resources.get_resource<T>();
        }

        template <typename T>
        [[nodiscard]] auto has_resource() const -> bool {
            return _resources.has_resource<T>();
        }

        template <typename T>
        void remove_resource() {
            _resources.remove_resource<T>();
        }

    private:
        template <class... Components, typename Function>
        static auto make_system(Function &&func) -> std::function<void(registry &)> {
            return [func = std::forward<Function>(func)](registry &reg) mutable -> auto {
                func(reg, reg.get_components<Components>()...);
            };
        }

        template <class Component>
        auto find_array() -> std::any & {
            auto found = _components_arrays.find(std::type_index(typeid(Component)));
            if (found == _components_arrays.end()) {
                throw std::runtime_error("Component array not found");
            }
            return found->second;
        }

        template <class Component>
        auto find_array() const -> std::any const & {
            auto found = _components_arrays.find(std::type_index(typeid(Component)));
            if (found == _components_arrays.end()) {
                throw std::runtime_error("Component array not found");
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
        float _freeze_left = 0.F; // s de gel restantes
        float _alpha = 0.F;
        resources _resources;
};
