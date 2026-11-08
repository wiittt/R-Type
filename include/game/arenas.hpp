/*
** EPITECH PROJECT, 2026
** arenas
** File description:
** Smash arenas: the stage and its platforms. Chosen with "arena" in the rules file
*/

#ifndef GAME_ARENAS_HPP_
    #define GAME_ARENAS_HPP_

    #pragma once
    #include <array>
    #include <span>
    #include <string_view>
    #include "engine/math/vec2.hpp"

    // Un rectangle du décor en px : coin haut-gauche et taille. La fenêtre du client fait 1280x720.
    struct arena_rect {
        vec2 pos;
        vec2 size;
    };

    // Une arène : un sol solide et des plateformes traversables par le bas (one_way).
    // Les joueurs apparaissent au-dessus du sol, répartis sur sa largeur.
    struct arena_layout {
        std::string_view name;
        arena_rect stage;
        std::span<arena_rect const> platforms;
    };

    // classic : un grand sol et une plateforme au milieu.
    inline constexpr std::array<arena_rect, 1> CLASSIC_PLATFORMS{{
        {vec2{490.F, 410.F}, vec2{300.F, 20.F}},
    }};

    // twin : un sol plus court et deux plateformes, une de chaque côté.
    inline constexpr std::array<arena_rect, 2> TWIN_PLATFORMS{{
        {vec2{340.F, 400.F}, vec2{220.F, 20.F}},
        {vec2{720.F, 400.F}, vec2{220.F, 20.F}},
    }};

    // La première est celle par défaut.
    inline constexpr std::array<arena_layout, 2> ARENAS{{
        {"classic", {vec2{240.F, 560.F}, vec2{800.F, 60.F}}, CLASSIC_PLATFORMS},
        {"twin", {vec2{290.F, 560.F}, vec2{700.F, 60.F}}, TWIN_PLATFORMS},
    }};
    inline constexpr std::string_view DEFAULT_ARENA = ARENAS[0].name;

    // nullptr si aucune arène ne porte ce nom.
    constexpr auto find_arena(std::string_view name) -> arena_layout const *
    {
        for (auto const &arena : ARENAS) {
            if (arena.name == name)
                return &arena;
        }
        return nullptr;
    }

#endif /* !GAME_ARENAS_HPP_ */
