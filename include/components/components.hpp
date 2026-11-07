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
        constexpr float DEFAULT_ACCEL      = 60000.F; // px/s², contrôle du joueur : quasi instantané (run_speed en 1 tick)
        constexpr float DEFAULT_DRAG       = 1200.F;  // px/s², freinage de l'élan (knockback, planer en l'air)
        constexpr float DEFAULT_DROP_TIME  = 0.2F;    // s passées à ignorer les plateformes après "bas"

        //? Action en cours
        enum class player_state : std::uint8_t { IDLE, ATTACK, SPECIAL_ATTACK, HIT, SHIELD };

        struct state         { player_state state = player_state::IDLE; };
        struct lives         { int lives = 3; };
        struct damage        { float percentage = 0.F; };// % de dégâts cumulés

        //? Arène
        struct arena_bounds  { vec2 min; vec2 max; };    // px, zone de jeu (sortie = KO). Une seule entité.
        struct spawn_point   { vec2 p; };                // px, où le joueur réapparaît après un KO
        struct eliminated    {};                         // marqueur : plus de vies, ne joue plus

        //? Inputs
        struct input_actions {
            bool left = false, right = false, down = false;
            bool jump = false, attack = false, special = false, shield = false;
        };

        //? Infos déplacement
        struct move_stats {
            float run_speed  = DEFAULT_RUN_SPEED;
            float jump_speed = DEFAULT_JUMP_SPEED;
            float accel      = DEFAULT_ACCEL; // vitesse X vers la vitesse voulue (joueur qui contrôle)
            float drag       = DEFAULT_DRAG;  // vitesse X vers 0 quand on subit (knockback) ou plane
        };
    }

#endif /* !COMPONENTS_HPP_ */
