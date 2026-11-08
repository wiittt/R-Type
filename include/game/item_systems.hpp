/*
** EPITECH PROJECT, 2026
** item_systems
** File description:
** items: spawning, pickup, boosts and throwable bombs
*/

#ifndef ITEM_SYSTEMS_HPP_
    #define ITEM_SYSTEMS_HPP_

    #pragma once
    #include <cstdint>
    #include <random>
    #include <vector>
    #include "components/components.hpp"
    #include "engine/ecs/registry.hpp"
    #include "engine/ecs/sparse_array.hpp"
    #include "game/items_config.hpp"

    constexpr float BOMB_ARM_TIME = 0.3F;        // s : son lanceur ne la déclenche pas
    constexpr float BOMB_THROW_LIFT = 0.6F;      // part de throw_speed donnée vers le haut
    constexpr float BOMB_HEIGHT_RATIO = 0.25F;   // hauteur de départ, en part du corps du lanceur
    constexpr float BOMB_MIN_BOUNCE_SPEED = 120.F; // px/s : en dessous, la bombe ne rebondit plus

    //? Décompte les boosts ; à zéro, le multiplicateur revient à 1.
    void boost_system(registry &, sparse_array<component::boost> &);

    //? Un joueur vivant dont le corps chevauche un objet le ramasse (premier trouvé) :
    //? l'objet est détruit et son effet appliqué (soin des %, boost de vitesse / saut, ou objet
    //? tenu pour une bombe : refusé si le joueur en tient déjà un, l'objet reste alors au sol).
    //? Enregistré par register_physics_systems : rien à faire côté serveur.
    void pickup_system(registry &,
        sparse_array<component::position> const &,
        sparse_array<component::collider> const &,
        sparse_array<component::item> const &,
        sparse_array<component::lives> const &,
        sparse_array<component::damage> &,
        sparse_array<component::boost> &,
        sparse_array<component::held_item> const &);

    //? Mémorise la vitesse du début de tick (avant gravité et collisions) pour les rebonds.
    void bomb_prepare_system(registry &,
        sparse_array<component::velocity> const &,
        sparse_array<component::bomb> &);

    //? Rebond sur le décor, puis explosion au contact d'un joueur ou à la fin de la mèche.
    //? Une explosion ajoute un 'explosion_hit' par joueur dans le rayon (voir take_explosions).
    void bomb_system(registry &,
        sparse_array<component::position> const &,
        sparse_array<component::velocity> &,
        sparse_array<component::collider> const &,
        sparse_array<component::grounded> const &,
        sparse_array<component::bomb> &,
        sparse_array<component::lives> const &);

    //? Un joueur touché par une explosion. 'box' porte dégâts et recul, comme une hit_box de combat :
    //? le serveur appelle hitPlayer(victime, box, toward_left, slotOf(owner)).
    struct explosion_hit {
        std::size_t victim = 0;
        std::size_t owner = 0;
        bool toward_left = false; // la victime est poussée vers la gauche
        component::hit_box box;
    };

    //? Ressource du registre (créée par register_physics_systems).
    struct explosion_log {
        std::vector<explosion_hit> hits;
    };

    //? Rend les explosions du dernier tick et vide le journal. A appeler après run_systems.
    [[nodiscard]] auto take_explosions(registry &) -> std::vector<explosion_hit>;

    //? Si 'thrower' tient une bombe : la lance devant lui, lui retire l'objet, renvoie true.
    //? Sinon false : le serveur fait alors l'attaque normale. A appeler HORS des systèmes.
    auto throw_held_item(registry &, std::size_t thrower, bool facing_left, items_config const &) -> bool;

    //? Zone d'apparition : x aléatoire dans [x_min, x_max], depuis la hauteur y (les objets tombent).
    struct item_area {
        float x_min = 0.F;
        float x_max = 0.F;
        float y = 0.F;
    };

    //? Fait apparaître des objets à intervalle aléatoire (max_active en même temps).
    //? A appeler HORS des systèmes (comme la création d'un rocher), seulement pendant un combat.
    class item_spawner {
        public:
            item_spawner(items_config config, item_area area, std::uint32_t seed);

            void update(registry &, float delta_time);
            [[nodiscard]] auto config() const -> items_config const & { return m_config; }
            //? Fin de combat : détruit objets au sol et bombes, retire les objets tenus.
            static void clear(registry &);

        private:
            [[nodiscard]] auto next_interval() -> float;
            void spawn(registry &);

            items_config m_config;
            item_area m_area;
            std::mt19937 m_random;
            float m_timer = 0.F;
    };

#endif /* !ITEM_SYSTEMS_HPP_ */
