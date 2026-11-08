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

        //? Jamais un champ du même nom que sa struct : MSVC (Windows) ne le compile pas.
        struct state         { player_state current = player_state::IDLE; };
        struct lives         { int count = 3; };
        struct damage        { float percentage = 0.F; };// % de dégâts cumulés

        //? Arène
        struct arena_bounds  { vec2 min; vec2 max; };    // px, zone de jeu (sortie = KO). Une seule entité.
        struct spawn_point   { vec2 p; };                // px, où le joueur réapparaît après un KO
        struct eliminated    {};                         // marqueur : plus de vies, ne joue plus

        //? Objets ramassables (powerups). 'kind' = index de la définition dans items.json.
        enum class item_effect : std::uint8_t { HEAL, SPEED, JUMP, BOMB };
        struct item {
            item_effect effect = item_effect::HEAL;
            float value = 0.F;    // HEAL : % retirés ; SPEED / JUMP : multiplicateur
            float duration = 0.F; // s, boosts seulement
            std::uint8_t kind = 0;
        };
        //? Objet tenu par un joueur (un seul à la fois) : 'kind' = index dans items.json.
        //? ATTACK le lance au lieu de frapper (throw_held_item).
        struct held_item { std::uint8_t kind = 0; };
        //? Bombe lancée : rebondit sur le décor, explose au contact d'un joueur ou quand la mèche finit.
        struct bomb {
            std::size_t owner = 0;     // id de l'entité qui l'a lancée
            float fuse_left = 0.F;     // s avant l'explosion seule
            float arm_left = 0.F;      // s pendant lesquelles son lanceur ne la déclenche pas
            float radius = 0.F;        // px
            float damage = 0.F;        // %
            float knockback = 0.F;     // px/s à 0 %
            float knockback_scale = 0.F;
            float bounce = 0.F;        // 0 à 1 : part de la vitesse gardée à chaque rebond
            vec2 prev_velocity;        // vitesse au début du tick (avant les collisions)
        };
        //? Boosts actifs d'un joueur : multiplicateur actif tant que 'left' > 0.
        struct boost {
            float speed_mult = 1.F;
            float speed_left = 0.F;
            float jump_mult  = 1.F;
            float jump_left  = 0.F;
        };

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
