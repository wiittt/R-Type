/*
** EPITECH PROJECT, 2026
** sparse_array
** File description:
** sparse_array declaration
*/

#pragma once


#include <optional>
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

        auto operator[](size_type idx) -> reference_type;
        auto operator[](size_type idx) const -> const_reference_type;

        auto begin() -> iterator;
        auto begin() const -> const_iterator;
        auto cbegin() const -> const_iterator;
        auto end() -> iterator;
        auto end() const -> const_iterator;
        auto cend() const -> const_iterator;

        auto size() const -> size_type;

        auto insert_at(size_type pos, Component const &component) -> reference_type;
        auto insert_at(size_type pos, Component &&component) -> reference_type;

        template <class... Params>
        auto emplace_at(size_type pos, Params &&...params) -> reference_type;

        void erase(size_type pos);

        auto get_index(value_type const &val) const -> size_type;

    private:
        void resize_vec(size_type pos);

        container_t _data;
};

#include "sparse_array.tpp"