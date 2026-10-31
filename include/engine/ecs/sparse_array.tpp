/*
** EPITECH PROJECT, 2026
** sparse_array
** File description:
** sparse_array template implementation
*/

#pragma once

#include "sparse_array.hpp"

#include <memory>
#include <utility>

template <typename Component>
auto sparse_array<Component>::operator[](size_type idx) -> reference_type {
    return _data[idx];
}

template <typename Component>
auto sparse_array<Component>::operator[](size_type idx) const -> const_reference_type {
    return _data[idx];
}

template <typename Component>
auto sparse_array<Component>::begin() -> iterator {
    return _data.begin();
}

template <typename Component>
auto sparse_array<Component>::begin() const -> const_iterator {
    return _data.begin();
}

template <typename Component>
auto sparse_array<Component>::cbegin() const -> const_iterator {
    return _data.cbegin();
}

template <typename Component>
auto sparse_array<Component>::end() -> iterator {
    return _data.end();
}

template <typename Component>
auto sparse_array<Component>::end() const -> const_iterator {
    return _data.end();
}

template <typename Component>
auto sparse_array<Component>::cend() const -> const_iterator {
    return _data.cend();
}

template <typename Component>
auto sparse_array<Component>::size() const -> size_type {
    return _data.size();
}

template <typename Component>
auto sparse_array<Component>::insert_at(size_type pos, Component const &component) -> reference_type {
    resize_vec(pos);
    _data[pos] = component;
    return _data[pos];
}

template <typename Component>
auto sparse_array<Component>::insert_at(size_type pos, Component &&component) -> reference_type {
    resize_vec(pos);
    _data[pos] = std::move(component);
    return _data[pos];
}

template <typename Component>
template <class... Params>
auto sparse_array<Component>::emplace_at(size_type pos, Params &&...params) -> reference_type {
    resize_vec(pos);
    _data[pos].emplace(std::forward<Params>(params)...);
    return _data[pos];
}

template <typename Component>
void sparse_array<Component>::erase(size_type pos) {
    if (pos < _data.size()) {
        _data[pos].reset();
    }
}

template <typename Component>
auto sparse_array<Component>::get_index(value_type const &val) const -> size_type {
    for (size_type i = 0; i < _data.size(); ++i) {
        if (std::addressof(_data[i]) == std::addressof(val)) {
            return i;
        }
    }
    return _data.size();
}

template <typename Component>
void sparse_array<Component>::resize_vec(size_type pos) {
    if (pos >= _data.size()) {
        _data.resize(pos + 1);
    }
}
