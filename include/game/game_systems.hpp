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
    //? En SHIELD, ATTACK ou SPECIAL_ATTACK : vitesse X à 0 et pas de saut.
    void input_system(registry &,
        sparse_array<component::input_actions> const &,
        sparse_array<component::move_stats> const &,
        sparse_array<component::state> const &,
        sparse_array<component::grounded> const &,
        sparse_array<component::velocity> &,
        sparse_array<component::boost> const &);

    //? "Bas" appuyé en étant au sol : l'entité ignore les plateformes traversables un court instant.
    //? Rien en HIT, en SHIELD ni pendant une attaque.
    void drop_input_system(registry &,
        sparse_array<component::input_actions> const &,
        sparse_array<component::state> const &,
        sparse_array<component::grounded> const &,
        sparse_array<component::drop_through> &);

    //? KO : le CENTRE du corps (collider) sort de arena_bounds -> une vie en moins.
    //? Il reste des vies : réapparition à spawn_point (vitesse 0, dégâts 0, état IDLE,
    //? previous_position.initialized = false). Sinon : marqueur 'eliminated'.
    void ko_system(registry &,
        sparse_array<component::position> &,
        sparse_array<component::velocity> &,
        sparse_array<component::collider> const &,
        sparse_array<component::lives> &,
        sparse_array<component::spawn_point> const &,
        sparse_array<component::arena_bounds> const &,
        sparse_array<component::damage> &,
        sparse_array<component::state> &,
        sparse_array<component::previous_position> &);

    //? Enregistre TOUS les composants : ceux du moteur + ceux du jeu (serveur ET client).
    void register_components(registry &);

    //? Enregistre les systèmes dans l'ordre :
    //? snapshot, boosts, input, drop, drop_through, gravité, déplacer-et-résoudre, plateformes, position,
    //? durée de vie, rapport de touches, KO, ramassage des objets.
    //? Les systèmes du jeu (combat...) s'ajoutent APRÈS cet appel.
    void register_physics_systems(registry &);

#endif /* !GAME_SYSTEMS_HPP_ */
