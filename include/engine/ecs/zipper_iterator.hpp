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

        zipper_iterator(iterator_tuple const &it_tuple, std::size_t max)  //! begin, idx = 0
            : _current(it_tuple), _max(max) {
            if (_max > 0 && !all_set(_seq)) {
                incr_all(_seq);
            }
        }

        zipper_iterator(iterator_tuple const &it_tuple, std::size_t max, std::size_t idx)  //! end, idx = max
            : _current(it_tuple), _max(max), _idx(idx) {}

        zipper_iterator(zipper_iterator const &) = default;
        auto operator=(zipper_iterator const &) -> zipper_iterator & = default;

        auto operator++() -> zipper_iterator & {
            incr_all(_seq);
            return *this;
        }

        auto operator++(int) -> zipper_iterator {
            zipper_iterator tmp = *this;
            incr_all(_seq);
            return tmp;
        }

        auto operator*() const -> value_type { return to_value(_seq); }
        [[nodiscard]] auto index() const -> std::size_t { return _idx; }

        friend auto operator==(zipper_iterator const &lhs, zipper_iterator const &rhs) -> bool {
            return lhs._idx == rhs._idx;
        }

        friend auto operator!=(zipper_iterator const &lhs, zipper_iterator const &rhs) -> bool {
            return !(lhs == rhs);
        }

    private:
        template <std::size_t... Is>
        void incr_all(std::index_sequence<Is...> sequence) {
            do {
                (..., ++std::get<Is>(_current));
                ++_idx;
            } while (_idx < _max && !all_set(_seq));
        }

        template <std::size_t... Is>
        auto all_set(std::index_sequence<Is...> sequence) const -> bool {
            return (... && std::get<Is>(_current)->has_value());
        }

        template <std::size_t... Is>
        auto to_value(std::index_sequence<Is...> sequence) const -> value_type {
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

        zipper(Containers &...containers)
            : _begin(std::make_tuple(containers.begin()...)),
              _end(_compute_end(containers...)),
              _size(_compute_size(containers...))
        {}

        auto begin() -> iterator { return iterator(_begin, _size); }
        auto end() -> iterator { return iterator(_end, _size, _size); }

    private:
        static auto _compute_size(Containers &...containers) -> std::size_t {
            return std::min({static_cast<std::size_t>(containers.size())...});
        }

        static auto _compute_end(Containers &...containers) -> iterator_tuple {
            std::size_t size = _compute_size(containers...);
            return std::make_tuple((containers.begin() + size)...);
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
        explicit indexed_zipper_iterator(base_t const &iterator) : _it(iterator) {}

        auto operator++() -> indexed_zipper_iterator & { ++_it; return *this; }
        auto operator++(int) -> indexed_zipper_iterator { auto tmp = *this; ++_it; return tmp; }

        auto operator*() const -> value_type {
            return std::tuple_cat(std::make_tuple(_it.index()), *_it);
        }

        friend auto operator==(indexed_zipper_iterator const &lhs, indexed_zipper_iterator const &registry) -> bool {
            return lhs._it == registry._it;
        }
        friend auto operator!=(indexed_zipper_iterator const &lhs, indexed_zipper_iterator const &registry) -> bool {
            return !(lhs == registry);
        }

    private:
        base_t _it;
};

template <class... Containers>
class indexed_zipper {
    public:
        using iterator = indexed_zipper_iterator<Containers...>;
        indexed_zipper(Containers &...containers) : _zip(containers...) {}
        auto begin() -> iterator { return iterator(_zip.begin()); }
        auto end() -> iterator { return iterator(_zip.end()); }

    private:
        zipper<Containers...> _zip;
};
