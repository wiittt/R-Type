/*
** EPITECH PROJECT, 2026
** systems
** File description:
** reference of the systems
*/

#pragma once

#ifndef SYSTEMS_HPP_
    #define SYSTEMS_HPP_

    #include "engine/ecs/registry.hpp"
    #include "engine/ecs/sparse_array.hpp"
    #include "components/components.hpp"
    #include "engine/render/render_components.hpp"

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

    //? Copie la position actuelle dans previous_position pour toutes les entités.
    //? previous_position.initialized = true pour indiquer que la position a été snapshottée au moins une fois.
    //? Les entités sans previous_position ne sont pas affectées.
    //? Le système est appelé APRÈS le rendu, pour que la position précédente soit celle du dernier rendu.
    void snapshot_system(registry & /*reg*/,
        sparse_array<component::position> const &positions,
        sparse_array<component::previous_position> &previous_positions);

#endif /* !SYSTEMS_HPP_ */
