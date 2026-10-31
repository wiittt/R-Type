/*
** EPITECH PROJECT, 2026
** resources
** File description:
** handle the resources
*/

#pragma once

#include <memory>
#include <stdexcept>
#include <typeindex>
#include <unordered_map>
#include <utility>

class resources {
    public:
        template <typename T, typename... Args>
        auto set_resource(Args &&...args) -> T & {
            auto new_res = std::make_shared<T>(std::forward<Args>(args)...);
            T& ref = *new_res;

            _resources[std::type_index(typeid(T))] = std::move(new_res);
            return ref;
        }

        template <typename T>
        auto get_resource() -> T & {
            auto res = _resources.find(std::type_index(typeid(T)));

            if (res != _resources.end()) {
                return *static_cast<T *>(res->second.get());
            }
            throw std::out_of_range("Resource not found");
        }

        template <typename T>
        [[nodiscard]] auto has_resource() const -> bool {
            return _resources.find(std::type_index(typeid(T))) != _resources.end();
        }

        template <typename T>
        void remove_resource() {
            _resources.erase(std::type_index(typeid(T)));
        }

    private:
        std::unordered_map<std::type_index, std::shared_ptr<void>> _resources;
};
