/*
** EPITECH PROJECT, 2026
** json_helpers
** File description:
** shared helpers to read and validate a section of a json config
*/

#ifndef JSON_HELPERS_HPP_
    #define JSON_HELPERS_HPP_

    #pragma once
    #include <algorithm>
    #include <cmath>
    #include <initializer_list>
    #include <stdexcept>
    #include <string>
    #include <string_view>
    #include "nlohmann/json.hpp"

    //? Helpers communs à tous les loaders (moteur et jeu) : mêmes règles, mêmes messages.
    namespace engine::json_util {

        //? Si la clé existe, écrase "target". Sinon la valeur par défaut reste.
        inline void read_float(nlohmann::json const &section, std::string const &key, float &target)
        {
            if (!section.contains(key)) {
                return;
            }
            if (!section.at(key).is_number()) {
                throw std::runtime_error(key + " must be a number");
            }
            target = section.at(key).get<float>();
            if (!std::isfinite(target)) {
                throw std::runtime_error(key + " must be finite");
            }
        }

        //? Idem pour un entier (un nombre à virgule est refusé).
        inline void read_int(nlohmann::json const &section, std::string const &key, int &target)
        {
            if (!section.contains(key)) {
                return;
            }
            if (!section.at(key).is_number_integer()) {
                throw std::runtime_error(key + " must be an integer");
            }
            target = section.at(key).get<int>();
        }

        //? Idem pour un texte.
        inline void read_string(nlohmann::json const &section, std::string const &key, std::string &target)
        {
            if (!section.contains(key)) {
                return;
            }
            if (!section.at(key).is_string()) {
                throw std::runtime_error(key + " must be a string");
            }
            target = section.at(key).get<std::string>();
        }

        //? Section : doit être un objet, et ne contenir que les champs autorisés.
        inline void check_section(nlohmann::json const &section, std::string const &name,
            std::initializer_list<std::string_view> allowed)
        {
            if (!section.is_object()) {
                throw std::runtime_error(name + " config must be an object");
            }
            for (auto const &entry : section.items()) {
                if (std::ranges::find(allowed, std::string_view(entry.key())) == allowed.end()) {
                    throw std::runtime_error("unknown " + name + " field: " + entry.key());
                }
            }
        }

        //? Remplit une section et préfixe toute erreur par son nom.
        template <typename Fn>
        void parse_section(std::string const &name, nlohmann::json const &section, Fn &&fill)
        {
            try {
                fill(section);
            } catch (std::runtime_error const &e) {
                throw std::runtime_error("Failed to parse " + name + " config: " + std::string(e.what()));
            }
        }
    }

#endif /* !JSON_HELPERS_HPP_ */
