/*
** EPITECH PROJECT, 2026
** game_systems
** File description:
** Smash rules on top of the engine: game components, input system, registration
*/

#pragma once

#ifndef GAME_SYSTEMS_HPP_
    #define GAME_SYSTEMS_HPP_

    #include "components/components.hpp"
    #include "engine/ecs/registry.hpp"
    #include "engine/ecs/sparse_array.hpp"
    #include "engine/ecs/systems.hpp"

    //? Vitesse X : le joueur la rapproche de la vitesse voulue (accel), mais un élan (knockback,
    //? planer en l'air) ne décroît que de 'drag' par seconde : plus d'arrêt net. + saut.
    void input_system(registry &,
        sparse_array<component::input_actions> const &,
        sparse_array<component::move_stats> const &,
        sparse_array<component::state> const &,
        sparse_array<component::grounded> const &,
        sparse_array<component::velocity> &);

    //? "Bas" appuyé en étant au sol : l'entité ignore les plateformes traversables un court instant.
    void drop_input_system(registry &,
        sparse_array<component::input_actions> const &,
        sparse_array<component::state> const &,
        sparse_array<component::grounded> const &,
        sparse_array<component::drop_through> &);

    //? Enregistre TOUS les composants : ceux du moteur + ceux du jeu (serveur ET client).
    void register_components(registry &);

    //? Enregistre les systèmes dans l'ordre :
    //? snapshot, input, drop, drop_through, gravité, déplacer-et-résoudre, position, durée de vie, rapport de touches.
    //? Les systèmes du jeu (combat...) s'ajoutent APRÈS cet appel.
    void register_physics_systems(registry &);

#endif /* !GAME_SYSTEMS_HPP_ */
