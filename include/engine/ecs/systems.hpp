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
    #include "engine/components/components.hpp"
    #include "engine/render/render_components.hpp"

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

    //? Plateformes traversables (one_way) : bloquent seulement une entité qui TOMBE et dont les
    //? pieds étaient au-dessus du dessus de la plateforme au début du tick. Par le bas, ou
    //? pendant un drop_through, on passe. Tourne APRÈS move_and_collide_system.
    void one_way_platform_system(registry &registry,
        sparse_array<component::position> &,
        sparse_array<component::velocity> &,
        sparse_array<component::collider> const &,
        sparse_array<component::grounded> &,
        sparse_array<component::one_way> const &,
        sparse_array<component::drop_through> const &);

    //? Décompte drop_through.time_left vers 0.
    void drop_through_system(registry &registry,
        sparse_array<component::drop_through> &);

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

    //? Avance 'time' de dt tant que 'held' (plafonné à max_time). Ne remet jamais à 0 : c'est au jeu.
    void charge_system(registry &registry,
        sparse_array<component::charge> &);

    //? Avancement de la charge, 0 (rien) à 1 (pleine).
    [[nodiscard]] auto charge_ratio(component::charge const &) -> float;

    //? Multiplicateurs atteints à pleine charge (1 = inchangé). Interpolés linéairement avec le ratio.
    struct charge_scaling {
        float damage_mult    = 2.F;
        float knockback_mult = 1.8F;
        float size_mult      = 1.3F;
    };

    //? Zone d'attaque renforcée par la charge : dégâts, recul et taille. ratio 0 = 'base' telle quelle.
    //? La taille grandit depuis le bord proche du lanceur (offset conservé côté lanceur).
    [[nodiscard]] auto charged_hit_box(component::hit_box const &base, float ratio,
        charge_scaling const &scaling = {}) -> component::hit_box;

    //? Copie position dans previous_position (et passe initialized à true).
    //? Les entités sans previous_position ne sont pas affectées.
    //? Tourne UNE fois par tick, AVANT les systèmes qui déplacent (sinon previous = current).
    void snapshot_system(registry & /*reg*/,
        sparse_array<component::position> const &positions,
        sparse_array<component::previous_position> &previous_positions);

    //? Enregistre les composants GÉNÉRIQUES du moteur (+ sprite et previous_position).
    //? Serveur ET client. Les composants du jeu : register_components (game/game_systems.hpp).
    void register_engine_components(registry &);

    //? Enregistre seulement snapshot_system. A appeler EN PREMIER dans le tick.
    void register_snapshot_system(registry &);

    //? Enregistre les systèmes de physique du moteur dans l'ordre :
    //? drop_through, gravité, déplacer-et-résoudre, plateformes, position, durée de vie, rapport de touches, charge.
    //? Crée la ressource physics_config si elle n'existe pas déjà.
    void register_engine_systems(registry &);

#endif /* !SYSTEMS_HPP_ */
