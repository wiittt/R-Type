/*
** EPITECH PROJECT, 2026
** sparse_array
** File description:
** sparse_array template implementation
*/

#include "engine/ecs/sparse_array.hpp"
#include "components/components.hpp"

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

template class sparse_array<component::position>;
template class sparse_array<component::velocity>;
template class sparse_array<component::gravity_scale>;
template class sparse_array<component::grounded>;
template class sparse_array<component::collider>;
template class sparse_array<component::solid>;
template class sparse_array<component::one_way>;
template class sparse_array<component::hit_box>;
template class sparse_array<component::owner>;
template class sparse_array<component::touches>;
template class sparse_array<component::lifetime>;
template class sparse_array<component::state>;
template class sparse_array<component::lives>;
template class sparse_array<component::damage>;
template class sparse_array<component::arena_bounds>;
template class sparse_array<component::input_actions>;
template class sparse_array<component::move_stats>;
