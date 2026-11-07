/*
** EPITECH PROJECT, 2026
** camera
** File description:
** dynamic camera (pure maths, no SFML): framing of the players
*/

#ifndef CAMERA_HPP_
    #define CAMERA_HPP_

    #pragma once
    #include <optional>
    #include <vector>
    #include "engine/math/vec2.hpp"

    namespace engine {

        constexpr float DEFAULT_CAMERA_MARGIN       = 150.F;       // px ajoutés autour de la boîte englobante
        constexpr float DEFAULT_CAMERA_MIN_WIDTH    = 800.F;       // zoom max (largeur visible minimale)
        constexpr float DEFAULT_CAMERA_MAX_WIDTH    = 3200.F;      // zoom min (largeur visible maximale)
        constexpr float DEFAULT_CAMERA_ASPECT       = 16.F / 9.F;  // largeur / hauteur, constante (pas de déformation)
        constexpr float DEFAULT_CAMERA_FOLLOW_SPEED = 6.F;         // 1/s : plus grand =

        //? Rectangle en coordonnées MONDE (px) : coin haut-gauche et coin bas-droit.
        struct aabb { vec2 min; vec2 max; };

        //? Vue en coordonnées MONDE : le client la convertit en sf::View.
        struct camera { vec2 center; vec2 size; };

        struct camera_config {
            float margin       = DEFAULT_CAMERA_MARGIN;       // px ajoutés autour de la boîte englobante
            float min_width    = DEFAULT_CAMERA_MIN_WIDTH;       // zoom max (largeur visible minimale)
            float max_width    = DEFAULT_CAMERA_MAX_WIDTH;      // zoom min (largeur visible maximale)
            float aspect       = DEFAULT_CAMERA_ASPECT;  // largeur / hauteur, constante (pas de déformation)
            float follow_speed = DEFAULT_CAMERA_FOLLOW_SPEED;         // 1/s : plus grand = caméra plus nerveuse
        };

        //? Cadre les boîtes données. Vide => std::nullopt (la caméra ne bouge pas).
        [[nodiscard]] auto target_camera(std::vector<aabb> const &targets,
            camera_config const &config) -> std::optional<camera>;

        //? Rapproche 'current' de 'target' ; le pas dépend de dt (jamais du CPU), sans dépassement.
        [[nodiscard]] auto update_camera(camera const &current, camera const &target,
            float follow_speed, float delta_time) -> camera;
    }

#endif /* !CAMERA_HPP_ */
