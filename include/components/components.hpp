/*
** EPITECH PROJECT, 2026
** components
** File description:
** all of the components
*/

#ifndef COMPONENTS_HPP_
    #define COMPONENTS_HPP_

    #pragma once
    #include <cstddef>
    #include <vector>
    #include <cstdint>
    #include "engine/math/vec2.hpp"

    //? UNITÉS : position en pixels, origine en haut à gauche du rectangle,
    //? axe Y vers le bas. Vitesse en px/s, accélération en px/s², temps en s.
    namespace component {

        constexpr float GRAVITY        = 2000.F; // px/s², vers le bas (+y)
        constexpr float MAX_FALL_SPEED = 3000.F; // px/s, vitesse de chute max
        constexpr float DEFAULT_RUN_SPEED  = 400.F; // px/s
        constexpr float DEFAULT_JUMP_SPEED = 900.F; // px/s, impulsion vers le haut

        //? Action en cours

        enum class player_state : std::uint8_t { IDLE, ATTACK, SPECIAL_ATTACK, HIT, SHIELD };

        //? Données
        struct position      { vec2 p; };                // px, coin haut-gauche
        struct velocity      { vec2 v; };                // px/s
        struct gravity_scale { float scale = 1.; };     // 1 joueur, 0 projectile droit
        struct grounded      { bool grounded = false; }; // écrit par le système de collisions

        //? Collisions
        struct collider      { vec2 size; vec2 offset; };// corps physique, relatif à position
        struct solid         {};                         // marqueur : bloque de tous les côtés
        struct one_way       {};                         // marqueur : bloque seulement par le haut

        //? Combat
        struct hit_box {
            vec2  size;
            vec2  offset;
            float base_damage     = 0.F;  // % ajouté à la cible
            float base_knockback  = 0.F;  // px/s
            float knockback_scale = 0.F;  // px/s par % de dégâts de la cible
        };

        struct owner         { std::size_t id = 0; };    // id de l'entité propriétaire
        
        //? Rapport de touches : réécrit à chaque tick par hit_report_system sur l'entité qui
        //? porte une hit_box. Contient les ids des entités (avec collider) touchées.
        struct touches       { std::vector<std::size_t> victims; };
        struct lifetime      { float live_time = 0.F; }; // s restantes avant destruction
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
