/*
** EPITECH PROJECT, 2026
** config_loader
** File description:
** open a json file and fill the corresponding config
*/

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include "nlohmann/json.hpp"
#include "engine/config/config_loader.hpp"

using json = nlohmann::json;

namespace {
    //? Si la clé existe, écrase "target". Sinon la valeur par défaut reste.
    void read_float(json const &section, std::string const &key, float &target)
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

    auto physics_from_json(json const &section) -> physics_config
    {
        physics_config cfg;

        try {
            if (!section.is_object()) {
                throw std::runtime_error("physics config must be an object");
            }
            for (auto const &entry : section.items()) {
                if (entry.key() != "gravity" && entry.key() != "max_fall_speed") {
                    throw std::runtime_error("unknown physics field: " + entry.key());
                }
            }
            read_float(section, "gravity", cfg.gravity);
            if (cfg.gravity < 0.F) {
                throw std::runtime_error("gravity must be >= 0");
            }
            read_float(section, "max_fall_speed", cfg.max_fall_speed);
            if (cfg.max_fall_speed <= 0.F) {
                throw std::runtime_error("max_fall_speed must be > 0");
            }
        } catch (std::runtime_error const &e) {
            throw std::runtime_error("Failed to parse physics config: " + std::string(e.what()));
        }
        return cfg;
    }

    using section_parser = void (*)(json const &section, engine_config &cfg);

    struct section_entry {
        std::string_view name;
        section_parser parse;
    };

    //? Une ligne par section : son nom dans le JSON, et comment remplir engine_config.
    //? Ajouter une config = une fonction xxx_from_json + une ligne ici.
    constexpr std::array<section_entry, 1> SECTIONS{{
        {.name="physics", .parse=[](json const &section, engine_config &cfg) -> void { cfg.physics = physics_from_json(section); }},
    }};
}

auto config_loader::parse_config(std::string const &text) -> engine_config
{
    engine_config cfg;

    try {
        json const root = json::parse(text);

        if (!root.is_object()) {
            throw std::runtime_error("config root must be an object");
        }
        for (auto const &entry : root.items()) {
            const auto *const found = std::ranges::find_if(SECTIONS,
                [&entry](section_entry const &sec) -> bool { return sec.name == entry.key(); });

            if (found == SECTIONS.end()) {
                throw std::runtime_error("unknown config section: " + entry.key());
            }
            found->parse(entry.value(), cfg);
        }
        return cfg;
    } catch (json::exception const &e) {
        throw std::runtime_error("Failed to parse config: " + std::string(e.what()));
    }
}

auto config_loader::load_config(std::string const &path) -> engine_config
{
    std::ifstream ifs(path);

    if (ifs.fail()) {
        throw std::runtime_error("Failed to open config file: " + path);
    }
    std::string const text((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());

    return parse_config(text);
}
