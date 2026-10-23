/*
** EPITECH PROJECT, 2026
** zipper
** File description:
** zipper declaration, automate the component recherche
*/

#pragma once

#include <cstddef>
#include <iterator>
#include <tuple>
#include <utility>

template <class... Containers>
class zipper;

/*
Walks several sparse_arrays at once and skips every index where
at least one of them has no value (std::nullopt).
*/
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

        /* CONSTRUCTORS */
        struct args {
            std::size_t idx;
            std::size_t max;
        };
        zipper_iterator() = default;
        zipper_iterator(iterator_tuple const &it_tuple, std::size_t max);   // begin
        zipper_iterator(iterator_tuple const &it_tuple, args limits);       // end
        zipper_iterator(zipper_iterator const &) = default;
        auto operator=(zipper_iterator const &) -> zipper_iterator & = default;

        /* INCREMENT */
        auto operator++() -> zipper_iterator &;
        auto operator++(int) -> zipper_iterator;

        /* ACCESS */
        auto operator*() const -> value_type;
        [[nodiscard]] auto index() const -> std::size_t;

        /* COMPARISON */
        [[nodiscard]] auto operator==(zipper_iterator const &rhs) const -> bool;
        [[nodiscard]] auto operator!=(zipper_iterator const &rhs) const -> bool;

    private:
        template <std::size_t... Is>
        void incr_all(std::index_sequence<Is...> sequence);

        template <std::size_t... Is>
        auto all_set(std::index_sequence<Is...> sequence) const -> bool;

        template <std::size_t... Is>
        auto to_value(std::index_sequence<Is...> sequence) const -> value_type;

        iterator_tuple _current{};
        std::size_t _max = 0;
        std::size_t _idx = 0;
        static constexpr std::index_sequence_for<Containers...> _seq{};
};

/*
Range over several containers, limited to the size of the smallest one.
Usage: for (auto &&[pos, vel] : zipper(positions, velocities)) { ... }
*/
template <class... Containers>
class zipper {
    public:
        using iterator = zipper_iterator<Containers...>;
        using iterator_tuple = typename iterator::iterator_tuple;

        zipper(Containers &...containers);

        auto begin() -> iterator;
        auto end() -> iterator;

    private:
        static auto _compute_size(Containers &...containers) -> std::size_t;
        static auto _compute_end(Containers &...containers) -> iterator_tuple;

        iterator_tuple _begin;
        iterator_tuple _end;
        std::size_t _size;
};

/*
Same as zipper_iterator but the dereferenced tuple also starts with the entity index:
(index, comp1&, comp2&, ...)
*/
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
        explicit indexed_zipper_iterator(base_t const &iterator);

        auto operator++() -> indexed_zipper_iterator &;
        auto operator++(int) -> indexed_zipper_iterator;
        auto operator*() const -> value_type;

        [[nodiscard]] auto operator==(indexed_zipper_iterator const &rhs) const -> bool;
        [[nodiscard]] auto operator!=(indexed_zipper_iterator const &rhs) const -> bool;

    private:
        base_t _it;
};

template <class... Containers>
class indexed_zipper {
    public:
        using iterator = indexed_zipper_iterator<Containers...>;

        indexed_zipper(Containers &...containers);

        auto begin() -> iterator;
        auto end() -> iterator;

    private:
        zipper<Containers...> _zip;
};

#include "zipper_iterator.tpp" 