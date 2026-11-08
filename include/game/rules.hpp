/*
** EPITECH PROJECT, 2026
** rules
** File description:
** Smash match rules: gravity, lives, how a match ends. Read from a JSON file
*/

#ifndef GAME_RULES_HPP_
    #define GAME_RULES_HPP_

    #pragma once
    #include <cstdint>
    #include <string>
    #include "engine/physics/physics_config.hpp"
    #include "game/arenas.hpp"

    // Comment une partie se termine.
    enum class match_end : std::uint8_t {
        LIVES, // un joueur sans vie est éliminé, le dernier en vie gagne
        TIMER  // vies illimitées, à la fin du temps le meilleur score (KO - chutes) gagne
    };

    constexpr float MAX_GRAVITY = 20000.F;      // px/s²
    constexpr int DEFAULT_LIVES = 3;
    constexpr int MAX_LIVES = 99;              // envoyé sur 1 octet
    constexpr float DEFAULT_TIME_LIMIT = 180.F; // s
    constexpr float MIN_TIME_LIMIT = 1.F;       // s
    constexpr float MAX_TIME_LIMIT = 3600.F;    // s

    // Règles d'une partie. Un champ absent du fichier garde sa valeur par défaut.
    struct game_rules {
        float gravity = GRAVITY;               // px/s², vers le bas
        int lives = DEFAULT_LIVES;             // vies de chaque joueur (mode LIVES)
        match_end end = match_end::LIVES;
        float time_limit = DEFAULT_TIME_LIMIT; // s, durée de la partie (mode TIMER)
        std::string arena{DEFAULT_ARENA};      // nom d'une arène de game/arenas.hpp
    };

    // Même comportement que config_loader : clé inconnue, mauvais type ou valeur hors
    // bornes = std::runtime_error qui nomme la clé. Voir docs/Server/Rules.md.
    class rules_loader {
        public:
            static auto parse_rules(std::string const &text) -> game_rules;
            static auto load_rules(std::string const &path) -> game_rules;
    };

#endif /* !GAME_RULES_HPP_ */
