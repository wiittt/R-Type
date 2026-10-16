/*
** EPITECH PROJECT, 2026
** components
** File description:
** all of the components 
*/

#ifndef COMPONENTS_HPP_
    #define COMPONENTS_HPP_
    #include <SFML/System/Vector2.hpp>
    #include <SFML/Window/Keyboard.hpp>
    #include "engine/math/vec2.hpp"

    #pragma once

    //? UNITÉS : position en pixels, origine en haut à gauche du rectangle,
    //? axe Y vers le bas. Vitesse en px/s, accélération en px/s², temps en s.
    namespace component {

        constexpr float GRAVITY        = 2000.f; // px/s², vers le bas (+y)
        constexpr float MAX_FALL_SPEED = 3000.f; // px/s, vitesse de chute max

        enum player_state { ATTACK, SPECIAL_ATTACK, HIT, JUMP, SHIELD, FALLING, ON_GROUND };

        struct position      { vec2 p; };               // px, coin haut-gauche
        struct velocity      { vec2 v; };               // px/s
        struct gravity_scale { float scale = 1.f; };    // 1 joueur, 0 projectile droit
        struct grounded      { bool grounded = false; };
        struct solid         { bool is_solid = true; };
        struct one_way       { bool is_one_way = true; };// plateforme traversable par le bas
        struct state         { player_state state = FALLING; };
        struct lives         { int lives = 3; };
        struct damage        { float percentage = 0.f; };// % de dégâts cumulés
        struct lifetime      { float live_time = 0.f; }; // s restantes avant destruction
        struct owner         { std::size_t id = 0; };    // id de l'entité propriétaire (ex: tireur)
        struct hit_box       { vec2 size; vec2 offset; };// px, relatif à position
        struct arena_bounds  { vec2 min; vec2 max; };    // px, zone de jeu (sortie = KO)

        // Intentions du joueur, recupérer côté client ou serveur.
        struct input_actions {
            bool left = false, right = false, down = false;
            bool jump = false, attack = false, special = false, shield = false;
        };

        // Paramètres de déplacement.
        struct move_stats {
            float run_speed  = 400.f;  // px/s
            float jump_speed = 900.f;  // px/s, impulsion vers le haut
        };

        struct collider {}; // marqueur : l'entité participe aux collisions

    }

#endif /* !COMPONENTS_HPP_ */
