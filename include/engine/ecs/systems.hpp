/*
** EPITECH PROJECT, 2026
** systems
** File description:
** reference of the systems
*/

#ifndef SYSTEMS_HPP_
    #define SYSTEMS_HPP_

    #pragma once
    #include "engine/ecs/registry.hpp"
    #include "engine/ecs/sparse_array.hpp"
    #include "components/components.hpp"

    //? Gère inputs action, vitesse horizontale et saut
    void input_system(registry &,
        sparse_array<component::input_actions> const &,
        sparse_array<component::move_stats> const &,
        sparse_array<component::state> const &,
        sparse_array<component::grounded> const &,
        sparse_array<component::velocity> &);

    //? Accélération vers le bas (vitesse += g * scale * dt), plafonnée.
    void gravity_system(registry &registry,
        sparse_array<component::velocity> &,
        sparse_array<component::gravity_scale> const &);

    //? Déplace les entités SANS collider (les autres : move_and_collide_system).
    void position_system(registry &registry,
        sparse_array<component::position> &,
        sparse_array<component::velocity> const &,
        sparse_array<component::collider> const &);

    //? Déplace les acteurs (position + vitesse + collider + grounded) axe par axe et les
    //? empêche de pénétrer les solides.
    void move_and_collide_system(registry &registry,
        sparse_array<component::position> &,
        sparse_array<component::velocity> &,
        sparse_array<component::collider> const &,
        sparse_array<component::grounded> &,
        sparse_array<component::solid> const &);

    //? Décompte 'lifetime' à zéro, l'entité est détruite (suppression différée).
    void lifetime_system(registry &registry,
        sparse_array<component::lifetime> &);

    //? Pour chaque hit_box : liste (dans 'touches') les entités à collider qu'elle chevauche,
    //? sauf elle-même et son propriétaire.
    void hit_report_system(registry &registry,
        sparse_array<component::position> const &,
        sparse_array<component::hit_box> const &,
        sparse_array<component::collider> const &,
        sparse_array<component::owner> const &,
        sparse_array<component::touches> &);

    //? Enregistre TOUS les composants du catalogue (serveur ET client).
    void register_components(registry &);

    //? Enregistre les systèmes du moteur dans l'ordre :
    //? input, gravité, déplacer-et-résoudre, position, durée de vie, rapport de touches.
    //? Les systèmes du jeu (combat...) s'ajoutent APRÈS cet appel.
    void register_physics_systems(registry &);

#endif /* !SYSTEMS_HPP_ */
