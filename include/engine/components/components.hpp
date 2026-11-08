/*
** EPITECH PROJECT, 2026
** engine components
** File description:
** generic components: no game rule, usable by any game built on the engine
*/

#ifndef ENGINE_COMPONENTS_HPP_
    #define ENGINE_COMPONENTS_HPP_

    #pragma once
    #include <cstddef>
    #include <vector>
    #include "engine/math/vec2.hpp"

    //? UNITÉS : position en pixels, origine en haut à gauche du rectangle,
    //? axe Y vers le bas. Vitesse en px/s, accélération en px/s², temps en s.
    //? Les composants du rendu (sprite, previous_position) sont dans engine/render/.
    namespace component {

        //? Données
        struct position      { vec2 p; };                // px, coin haut-gauche
        struct velocity      { vec2 v; };                // px/s
        struct gravity_scale { float scale = 1.F; };     // 1 joueur, 0 projectile droit
        //? Jamais un champ du même nom que sa struct : MSVC (Windows) ne le compile pas.
        struct grounded      { bool on_ground = false; }; // écrit par le système de collisions

        //? Collisions
        struct collider      { vec2 size; vec2 offset; };// corps physique, relatif à position
        struct solid         {};                         // marqueur : bloque de tous les côtés
        struct one_way       {};                         // marqueur : bloque seulement par le haut
        struct drop_through  { float time_left = 0.F; }; // s pendant lesquelles l'entité ignore les one_way

        //? Zone d'attaque
        //? NB : les champs de dégâts/recul sont des données de jeu restées ici pour ne pas
        //? casser le serveur. A sortir du moteur (voir docs/Engine/architecture.md).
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

        //? Charge d'une action (attaque chargée) : 'time' monte tant que 'held', plafonné à
        //? 'max_time'. Le jeu met 'held' et remet 'time' à 0 après avoir lu le ratio.
        struct charge        { bool held = false; float time = 0.F; float max_time = 1.F; };
    }

#endif /* !ENGINE_COMPONENTS_HPP_ */
