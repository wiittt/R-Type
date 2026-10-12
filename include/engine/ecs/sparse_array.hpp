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

    public:
        sparse_array() = default;
        sparse_array(sparse_array const &) = default;
        sparse_array(sparse_array &&) noexcept = default;
        ~sparse_array() = default;
        sparse_array &operator=(sparse_array const &) = default;
        sparse_array &operator=(sparse_array &&) noexcept = default;

        reference_type operator[](size_type idx) { return _data[idx]; }
        const_reference_type operator[](size_type idx) const { return _data[idx]; }

        iterator begin() { return _data.begin(); }
        const_iterator begin() const { return _data.begin(); }
        const_iterator cbegin() const { return _data.cbegin(); }
        iterator end() { return _data.end(); }
        const_iterator end() const { return _data.end(); }
        const_iterator cend() const { return _data.cend(); }

        size_type size() const { return _data.size(); }

        reference_type insert_at(size_type pos, Component const &component) {
            resize_vec(pos);
            _data[pos] = component;
            return _data[pos];
        }

        reference_type insert_at(size_type pos, Component &&component) {
            resize_vec(pos);
            _data[pos] = std::move(component);
            return _data[pos];
        }

        template <class... Params>
        reference_type emplace_at(size_type pos, Params &&...params) {
            resize_vec(pos);
            _data[pos].emplace(std::forward<Params>(params)...);
            return _data[pos];
        }

        void erase(size_type pos) {
            if (pos < _data.size())
                _data[pos].reset();
        }

        size_type get_index(value_type const &val) const {
            for (size_type i = 0; i < _data.size(); ++i) {
                if (std::addressof(_data[i]) == std::addressof(val))
                    return i;
            }
            return _data.size();
        }

    private:
        void resize_vec(size_type pos) {
            if (pos >= _data.size())
                _data.resize(pos + 1);
        }

        container_t _data;
};