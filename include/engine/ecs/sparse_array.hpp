/*
** EPITECH PROJECT, 2026
** sparse_array
** File description:
** class template 
*/

#pragma once

#include <memory>
#include <optional>
#include <utility>
#include <vector>

template <typename Component>
class sparse_array {
    public:
        using value_type = std::optional<Component>;
        using reference_type = value_type &;
        using const_reference_type = value_type const &;
        using container_t = std::vector<value_type>;
        using size_type = typename container_t::size_type;
        using iterator = typename container_t::iterator;
        using const_iterator = typename container_t::const_iterator;

        sparse_array() = default;
        sparse_array(sparse_array const &) = default;
        sparse_array(sparse_array &&) noexcept = default;
        ~sparse_array() = default;
        auto operator=(sparse_array const &) -> sparse_array & = default;
        auto operator=(sparse_array &&) noexcept -> sparse_array & = default;

        auto operator[](size_type idx) -> reference_type { return _data[idx]; }
        auto operator[](size_type idx) const -> const_reference_type { return _data[idx]; }

        auto begin() -> iterator { return _data.begin(); }
        auto begin() const -> const_iterator { return _data.begin(); }
        auto cbegin() const -> const_iterator { return _data.cbegin(); }
        auto end() -> iterator { return _data.end(); }
        auto end() const -> const_iterator { return _data.end(); }
        auto cend() const -> const_iterator { return _data.cend(); }

        auto size() const -> size_type { return _data.size(); }

        auto insert_at(size_type pos, Component const &component) -> reference_type {
            resize_vec(pos);
            _data[pos] = component;
            return _data[pos];
        }

        auto insert_at(size_type pos, Component &&component) -> reference_type {
            resize_vec(pos);
            _data[pos] = std::move(component);
            return _data[pos];
        }

        template <class... Params>
        auto emplace_at(size_type pos, Params &&...params) -> reference_type {
            resize_vec(pos);
            _data[pos].emplace(std::forward<Params>(params)...);
            return _data[pos];
        }

        void erase(size_type pos) {
            if (pos < _data.size()) {
                _data[pos].reset();
            }
        }

        size_type get_index(value_type const &val) const {
            for (size_type i = 0; i < _data.size(); ++i) {
                if (std::addressof(_data[i]) == std::addressof(val)) {
                    return i;
                }
            }
            return _data.size();
        }

    private:
        void resize_vec(size_type pos) {
            if (pos >= _data.size()) {
                _data.resize(pos + 1);
            }
        }

        container_t _data;
};