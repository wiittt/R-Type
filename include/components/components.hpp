/*
** EPITECH PROJECT, 2026
** components
** File description:
** game components (Smash rules). The generic ones live in engine/components/
*/

#ifndef COMPONENTS_HPP_
    #define COMPONENTS_HPP_

    #pragma once
    #include <cstdint>
    //? Le jeu dépend du moteur (jamais l'inverse). Ce include garde le code existant du
    //? serveur/client compilable : "components/components.hpp" donne TOUS les composants.
    #include "engine/components/components.hpp"
    #include "engine/render/render_components.hpp"

    namespace component {

        constexpr float DEFAULT_RUN_SPEED  = 400.F; // px/s
        constexpr float DEFAULT_JUMP_SPEED = 900.F; // px/s, impulsion vers le haut

        //? Action en cours
        enum class player_state : std::uint8_t { IDLE, ATTACK, SPECIAL_ATTACK, HIT, SHIELD };

        struct state         { player_state state = player_state::IDLE; };
        struct lives         { int lives = 3; };
        struct damage        { float percentage = 0.F; };// % de dégâts cumulés

        //? Arène
        struct arena_bounds  { vec2 min; vec2 max; };    // px, zone de jeu (sortie = KO)

        //? Inputs
        struct input_actions {
            bool left = false, right = false, down = false;
            bool jump = false, attack = false, special = false, shield = false;
        };

        //? Infos déplacement
        struct move_stats {
            float run_speed  = DEFAULT_RUN_SPEED;
            float jump_speed = DEFAULT_JUMP_SPEED;
        };
    }

#endif /* !COMPONENTS_HPP_ */
