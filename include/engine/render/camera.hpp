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

        constexpr float DEFAULT_SHAKE_MAX_OFFSET = 24.F;  // px (monde) à trauma 1, caméra au zoom max
        constexpr float DEFAULT_SHAKE_DECAY      = 1.5F;  // trauma perdu par seconde
        constexpr float DEFAULT_SHAKE_FREQUENCY  = 40.F;  // rad/s de l'oscillation

        //? Tremblement : 'trauma' 0..1 (0 = calme). L'amplitude suit trauma² : les petits coups
        //? restent discrets, les gros (KO) secouent fort. Aucun hasard : déterministe.
        struct shake_state  { float trauma = 0.F; float time = 0.F; };
        struct shake_config {
            float max_offset      = DEFAULT_SHAKE_MAX_OFFSET;
            float decay           = DEFAULT_SHAKE_DECAY;
            float frequency       = DEFAULT_SHAKE_FREQUENCY;
            float reference_width = DEFAULT_CAMERA_MIN_WIDTH; // largeur visible où max_offset est exact
        };

        //? Ajoute du trauma (cumulatif, plafonné à 1). Ex : coup 0.3, gros coup 0.6, KO 1.
        void add_shake(shake_state &state, float amount);

        //? Avance le temps et fait décroître le trauma (jamais sous 0). A appeler à chaque frame.
        void update_shake(shake_state &state, shake_config const &config, float delta_time);

        //? Décalage MONDE à ajouter à camera.center. Proportionnel au zoom : même effet à l'écran
        //? caméra proche ou éloignée.
        [[nodiscard]] auto shake_offset(shake_state const &state, shake_config const &config,
            camera const &view) -> vec2;

        //? Cadre les boîtes données. Vide => std::nullopt (la caméra ne bouge pas).
        [[nodiscard]] auto target_camera(std::vector<aabb> const &targets,
            camera_config const &config) -> std::optional<camera>;

        //? Rapproche 'current' de 'target' ; le pas dépend de dt (jamais du CPU), sans dépassement.
        [[nodiscard]] auto update_camera(camera const &current, camera const &target,
            float follow_speed, float delta_time) -> camera;
    }

#endif /* !CAMERA_HPP_ */
