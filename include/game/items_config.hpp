/*
** EPITECH PROJECT, 2026
** items_config
** File description:
** pickable items (powerups) defined in a json file
*/

#ifndef ITEMS_CONFIG_HPP_
    #define ITEMS_CONFIG_HPP_

    #pragma once
    #include <string>
    #include <vector>
    #include "components/components.hpp"

    constexpr float DEFAULT_ITEM_INTERVAL_MIN = 10.F; // s
    constexpr float DEFAULT_ITEM_INTERVAL_MAX = 20.F; // s
    constexpr int   DEFAULT_ITEM_MAX_ACTIVE   = 2;
    constexpr float DEFAULT_ITEM_LIFETIME     = 15.F; // s avant de disparaître
    constexpr float DEFAULT_ITEM_SIZE         = 30.F; // px
    constexpr float DEFAULT_ITEM_WEIGHT       = 1.F;
    constexpr float MAX_ITEM_INTERVAL         = 3600.F;
    constexpr float MAX_ITEM_LIFETIME         = 3600.F;
    constexpr float MAX_ITEM_SIZE             = 500.F;
    constexpr float MAX_HEAL                  = 1000.F; // %
    constexpr float MAX_BOOST_MULTIPLIER      = 5.F;
    constexpr float MAX_BOOST_DURATION        = 60.F;   // s
    constexpr int   MAX_ITEM_ACTIVE           = 16;
    constexpr std::size_t MAX_ITEM_DEFINITIONS = 32;

    constexpr float DEFAULT_BOMB_THROW_SPEED = 500.F; // px/s
    constexpr float DEFAULT_BOMB_RADIUS      = 120.F; // px
    constexpr float DEFAULT_BOMB_DAMAGE      = 20.F;  // %
    constexpr float DEFAULT_BOMB_KNOCKBACK   = 600.F; // px/s à 0 %
    constexpr float DEFAULT_BOMB_KNOCKBACK_SCALE = 10.F; // px/s par % de la cible
    constexpr float DEFAULT_BOMB_BOUNCE      = 0.5F;
    constexpr float DEFAULT_BOMB_FUSE        = 4.F;   // s
    constexpr float MAX_BOMB_THROW_SPEED     = 3000.F;
    constexpr float MAX_BOMB_RADIUS          = 1000.F;
    constexpr float MAX_BOMB_DAMAGE          = 200.F;
    constexpr float MAX_BOMB_KNOCKBACK       = 5000.F;
    constexpr float MAX_BOMB_KNOCKBACK_SCALE = 100.F;
    constexpr float MAX_BOMB_FUSE            = 30.F;

    //? Paramètres d'une bombe (effet "bomb" seulement).
    struct bomb_params {
        float throw_speed = DEFAULT_BOMB_THROW_SPEED;
        float radius = DEFAULT_BOMB_RADIUS;
        float damage = DEFAULT_BOMB_DAMAGE;
        float knockback = DEFAULT_BOMB_KNOCKBACK;
        float knockback_scale = DEFAULT_BOMB_KNOCKBACK_SCALE;
        float bounce = DEFAULT_BOMB_BOUNCE;
        float fuse = DEFAULT_BOMB_FUSE;
    };

    struct item_definition {
        std::string name;
        component::item_effect effect = component::item_effect::HEAL;
        float value = 0.F;     // HEAL : % retirés ; SPEED / JUMP : multiplicateur (> 1)
        float duration = 0.F;  // s, boosts seulement
        std::string texture;   // nom dans la table d'assets (vide : rectangle)
        float width = DEFAULT_ITEM_SIZE;
        float height = DEFAULT_ITEM_SIZE;
        float weight = DEFAULT_ITEM_WEIGHT; // probabilité relative d'apparition
        bomb_params bomb;      // utilisé seulement si effect == BOMB
    };

    struct item_spawn_config {
        float interval_min = DEFAULT_ITEM_INTERVAL_MIN;
        float interval_max = DEFAULT_ITEM_INTERVAL_MAX;
        int max_active = DEFAULT_ITEM_MAX_ACTIVE;
        float lifetime = DEFAULT_ITEM_LIFETIME;
    };

    //? Liste vide = pas d'objets dans la partie.
    struct items_config {
        item_spawn_config spawn;
        std::vector<item_definition> items;
    };

    //? Même comportement que config_loader : clé inconnue, mauvais type ou valeur hors bornes
    //? = std::runtime_error qui nomme la clé. Voir docs/Game/items.md.
    class items_loader {
        public:
            static auto parse_items(std::string const &text) -> items_config;
            static auto load_items(std::string const &path) -> items_config;
    };

#endif /* !ITEMS_CONFIG_HPP_ */
