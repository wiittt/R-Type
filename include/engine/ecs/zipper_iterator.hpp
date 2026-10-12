/*
** EPITECH PROJECT, 2026
** zipper
** File description:
** automate the component recherche
*/

#pragma once

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <tuple>
#include <utility>

template <class... Containers>
class zipper;

template <class... Containers>
class zipper_iterator {
    template <class Container>
    using iterator_t = decltype(std::declval<Container &>().begin());

    template <class Container>
    using it_reference_t = typename iterator_t<Container>::reference;

    template <class Container>
    using component_ref_t = decltype(std::declval<it_reference_t<Container>>().value());

    public:
        using value_type = std::tuple<component_ref_t<Containers>...>;
        using reference = value_type;
        using pointer = void;
        using difference_type = std::ptrdiff_t;
        using iterator_category = std::input_iterator_tag;
        using iterator_tuple = std::tuple<iterator_t<Containers>...>;
        friend class zipper<Containers...>;

        zipper_iterator() = default;

        zipper_iterator(iterator_tuple const &it_tuple, std::size_t max, std::size_t idx = 0)
            : _current(it_tuple), _max(max), _idx(idx) {
            if (_idx < _max && !all_set(_seq))
                incr_all(_seq);
        }

        zipper_iterator(zipper_iterator const &) = default;
        zipper_iterator &operator=(zipper_iterator const &) = default;

        zipper_iterator &operator++() {
            incr_all(_seq);
            return *this;
        }

        zipper_iterator operator++(int) {
            zipper_iterator tmp = *this;
            incr_all(_seq);
            return tmp;
        }

        value_type operator*() const { return to_value(_seq); }
        std::size_t index() const { return _idx; }

        friend bool operator==(zipper_iterator const &l, zipper_iterator const &r) {
            return l._idx == r._idx;
        }
        friend bool operator!=(zipper_iterator const &l, zipper_iterator const &r) {
            return !(l == r);
        }

    private:
        template <std::size_t... Is>
        void incr_all(std::index_sequence<Is...>) {
            do {
                (..., ++std::get<Is>(_current));
                ++_idx;
            } while (_idx < _max && !all_set(_seq));
        }

        template <std::size_t... Is>
        bool all_set(std::index_sequence<Is...>) const {
            return (... && std::get<Is>(_current)->has_value());
        }

        template <std::size_t... Is>
        value_type to_value(std::index_sequence<Is...>) const {
            return std::tie(std::get<Is>(_current)->value()...);
        }

        iterator_tuple _current{};
        std::size_t _max = 0;
        std::size_t _idx = 0;
        static constexpr std::index_sequence_for<Containers...> _seq{};
};

template <class... Containers>
class zipper {
    public:
        using iterator = zipper_iterator<Containers...>;
        using iterator_tuple = typename iterator::iterator_tuple;

        zipper(Containers &...cs)
            : _begin(std::make_tuple(cs.begin()...)),
              _end(_compute_end(cs...)),
              _size(_compute_size(cs...))
        {}

        iterator begin() { return iterator(_begin, _size); }
        iterator end() { return iterator(_end, _size, _size); }

    private:
        static std::size_t _compute_size(Containers &...cs) {
            return std::min({static_cast<std::size_t>(cs.size())...});
        }

        static iterator_tuple _compute_end(Containers &...cs) {
            std::size_t n = _compute_size(cs...);
            return std::make_tuple((cs.begin() + n)...);
        }

        iterator_tuple _begin;
        iterator_tuple _end;
        std::size_t _size;
};


template <class... Containers>
class indexed_zipper_iterator {
    using base_t = zipper_iterator<Containers...>;

    public:
        using value_type = decltype(std::tuple_cat(std::declval<std::tuple<std::size_t>>(),
            std::declval<typename base_t::value_type>()));
        using reference = value_type;
        using pointer = void;
        using difference_type = std::ptrdiff_t;
        using iterator_category = std::input_iterator_tag;

        indexed_zipper_iterator() = default;
        explicit indexed_zipper_iterator(base_t const &it) : _it(it) {}

        indexed_zipper_iterator &operator++() { ++_it; return *this; }
        indexed_zipper_iterator operator++(int) { auto tmp = *this; ++_it; return tmp; }

        value_type operator*() const {
            return std::tuple_cat(std::make_tuple(_it.index()), *_it);
        }

        friend bool operator==(indexed_zipper_iterator const &l, indexed_zipper_iterator const &r) {
            return l._it == r._it;
        }
        friend bool operator!=(indexed_zipper_iterator const &l, indexed_zipper_iterator const &r) {
            return !(l == r);
        }

    private:
        base_t _it;
};

template <class... Containers>
class indexed_zipper {
    public:
        using iterator = indexed_zipper_iterator<Containers...>;
        indexed_zipper(Containers &...cs) : _zip(cs...) {}
        iterator begin() { return iterator(_zip.begin()); }
        iterator end() { return iterator(_zip.end()); }

    private:
        zipper<Containers...> _zip;
};
