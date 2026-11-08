/*
** EPITECH PROJECT, 2026
** zipper
** File description:
** zipper template implementation (included by zipper_iterator.hpp)
*/

#pragma once

#include "zipper_iterator.hpp"

#include <algorithm>
#include <cstddef>
#include <tuple>
#include <utility>

/* ZIPPER_ITERATOR: CONSTRUCTORS
The begin constructor moves to the first index where every component is set.
The end constructor (idx == max) never searches: end must not be dereferenced.
*/
template <class... Containers>
zipper_iterator<Containers...>::zipper_iterator(iterator_tuple const &it_tuple, std::size_t max)
    : _current(it_tuple), _max(max) {
    if (_max > 0 && !all_set(_seq)) {
        incr_all(_seq);
    }
}

template <class... Containers>
zipper_iterator<Containers...>::zipper_iterator(iterator_tuple const &it_tuple, args limits)
    : _current(it_tuple), _max(limits.max), _idx(limits.idx) {}

/* ZIPPER_ITERATOR: INCREMENT */
template <class... Containers>
auto zipper_iterator<Containers...>::operator++() -> zipper_iterator & {
    incr_all(_seq);
    return *this;
}

template <class... Containers>
auto zipper_iterator<Containers...>::operator++(int) -> zipper_iterator {
    zipper_iterator tmp = *this;

    incr_all(_seq);
    return tmp;
}

/* ZIPPER_ITERATOR: ACCESS */
template <class... Containers>
auto zipper_iterator<Containers...>::operator*() const -> value_type {
    return to_value(_seq);
}

template <class... Containers>
auto zipper_iterator<Containers...>::index() const -> std::size_t {
    return _idx;
}

/* ZIPPER_ITERATOR: COMPARISON
Only the index matters, the end iterator has idx == max.
*/
template <class... Containers>
auto zipper_iterator<Containers...>::operator==(zipper_iterator const &rhs) const -> bool {
    return _idx == rhs._idx;
}

template <class... Containers>
auto zipper_iterator<Containers...>::operator!=(zipper_iterator const &rhs) const -> bool {
    return !(*this == rhs);
}

/* ZIPPER_ITERATOR: INTERNAL HELPERS
incr_all advances every iterator at least once, then keeps going
until all components are set or the end is reached.
*/
template <class... Containers>
template <std::size_t... Is>
void zipper_iterator<Containers...>::incr_all(std::index_sequence<Is...> sequence) {
    do {
        (..., ++std::get<Is>(_current));
        ++_idx;
    } while (_idx < _max && !all_set(_seq));
}

template <class... Containers>
template <std::size_t... Is>
auto zipper_iterator<Containers...>::all_set(std::index_sequence<Is...> sequence) const -> bool {
    return (... && std::get<Is>(_current)->has_value());
}

template <class... Containers>
template <std::size_t... Is>
auto zipper_iterator<Containers...>::to_value(std::index_sequence<Is...> sequence) const -> value_type {
    return std::tie(std::get<Is>(_current)->value()...);
}

/* ZIPPER
The range stops at the size of the smallest container.
*/
template <class... Containers>
zipper<Containers...>::zipper(Containers &...containers)
    : _begin(std::make_tuple(containers.begin()...)),
      _end(_compute_end(containers...)),
      _size(_compute_size(containers...)) {}

template <class... Containers>
auto zipper<Containers...>::begin() -> iterator {
    return iterator(_begin, _size);
}

template <class... Containers>
auto zipper<Containers...>::end() -> iterator {
    return iterator(_end, typename iterator::args{_size, _size});
}

template <class... Containers>
auto zipper<Containers...>::_compute_size(Containers &...containers) -> std::size_t {
    return std::min({static_cast<std::size_t>(containers.size())...});
}

template <class... Containers>
auto zipper<Containers...>::_compute_end(Containers &...containers) -> iterator_tuple {
    auto const size = static_cast<std::ptrdiff_t>(_compute_size(containers...));

    return std::make_tuple((containers.begin() + size)...);
}

/* INDEXED_ZIPPER_ITERATOR
Wraps a zipper_iterator and prepends the entity index to the tuple.
*/
template <class... Containers>
indexed_zipper_iterator<Containers...>::indexed_zipper_iterator(base_t const &iterator)
    : _it(iterator) {}

template <class... Containers>
auto indexed_zipper_iterator<Containers...>::operator++() -> indexed_zipper_iterator & {
    ++_it;
    return *this;
}

template <class... Containers>
auto indexed_zipper_iterator<Containers...>::operator++(int) -> indexed_zipper_iterator {
    auto tmp = *this;

    ++_it;
    return tmp;
}

template <class... Containers>
auto indexed_zipper_iterator<Containers...>::operator*() const -> value_type {
    return std::tuple_cat(std::make_tuple(_it.index()), *_it);
}

template <class... Containers>
auto indexed_zipper_iterator<Containers...>::operator==(indexed_zipper_iterator const &rhs) const -> bool {
    return _it == rhs._it;
}

template <class... Containers>
auto indexed_zipper_iterator<Containers...>::operator!=(indexed_zipper_iterator const &rhs) const -> bool {
    return !(*this == rhs);
}

/* INDEXED_ZIPPER */
template <class... Containers>
indexed_zipper<Containers...>::indexed_zipper(Containers &...containers)
    : _zip(containers...) {}

template <class... Containers>
auto indexed_zipper<Containers...>::begin() -> iterator {
    return iterator(_zip.begin());
}

template <class... Containers>
auto indexed_zipper<Containers...>::end() -> iterator {
    return iterator(_zip.end());
}
