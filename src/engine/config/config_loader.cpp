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
#include <initializer_list>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#include <cstdint>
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

    //? Section : doit être un objet, et ne contenir que les champs autorisés.
    void check_section(json const &section, std::string const &name,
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
    void parse_section(std::string const &name, json const &section, Fn &&fill)
    {
        try {
            fill(section);
        } catch (std::runtime_error const &e) {
            throw std::runtime_error("Failed to parse " + name + " config: " + std::string(e.what()));
        }
    }

    auto physics_from_json(json const &section) -> physics_config
    {
        physics_config cfg;

        parse_section("physics", section, [&cfg](json const &sec) -> void {
            check_section(sec, "physics", {"gravity", "max_fall_speed"});
            read_float(sec, "gravity", cfg.gravity);
            if (cfg.gravity < 0.F) {
                throw std::runtime_error("gravity must be >= 0");
            }
            read_float(sec, "max_fall_speed", cfg.max_fall_speed);
            if (cfg.max_fall_speed <= 0.F) {
                throw std::runtime_error("max_fall_speed must be > 0");
            }
        });
        return cfg;
    }

    auto camera_from_json(json const &section) -> engine::camera_config
    {
        engine::camera_config cfg;

        parse_section("camera", section, [&cfg](json const &sec) -> void {
            check_section(sec, "camera",
                {"margin", "min_width", "max_width", "aspect", "follow_speed"});
            read_float(sec, "margin", cfg.margin);
            read_float(sec, "min_width", cfg.min_width);
            read_float(sec, "max_width", cfg.max_width);
            read_float(sec, "aspect", cfg.aspect);
            read_float(sec, "follow_speed", cfg.follow_speed);
            if (cfg.margin < 0.F) {
                throw std::runtime_error("margin must be >= 0");
            }
            if (cfg.min_width <= 0.F) {
                throw std::runtime_error("min_width must be > 0");
            }
            if (cfg.max_width < cfg.min_width) {
                throw std::runtime_error("max_width must be >= min_width");
            }
            if (cfg.aspect <= 0.F) {
                throw std::runtime_error("aspect must be > 0");
            }
            if (cfg.follow_speed <= 0.F) {
                throw std::runtime_error("follow_speed must be > 0");
            }
        });
        return cfg;
    }

    auto input_bindings_from_json(json const &section) -> input_bindings_config
    {
        input_bindings_config cfg;

        parse_section("input_bindings", section, [&cfg](json const &sec) -> void {
            check_section(sec, "input_bindings",
                {"left", "right", "down", "jump", "attack", "special", "shield"});
            for (auto const &entry : sec.items()) {
                if (!entry.value().is_string() || entry.value().get<std::string>().empty()) {
                    throw std::runtime_error(entry.key() + " must be a non-empty string");
                }
                cfg.keys[entry.key()] = entry.value().get<std::string>();
            }
        });
        return cfg;
    }

    //? Entrée de texture : { "name": ..., "id": ..., "path": ... }
    auto asset_entry_from_json(json const &item) -> engine::asset_entry
    {
        check_section(item, "asset", {"name", "id", "path"});
        for (auto const *key : {"name", "id", "path"}) {
            if (!item.contains(key)) {
                throw std::runtime_error(std::string("asset is missing ") + key);
            }
        }
        if (!item.at("name").is_string() || !item.at("path").is_string()) {
            throw std::runtime_error("asset name and path must be strings");
        }
        if (!item.at("id").is_number_unsigned()) {
            throw std::runtime_error("asset id must be a positive integer");
        }
        return {item.at("name").get<std::string>(), item.at("id").get<std::uint32_t>(),
            item.at("path").get<std::string>()};
    }

    auto assets_from_json(json const &section) -> engine::asset_table
    {
        std::vector<engine::asset_entry> entries;
        engine::asset_table table;

        parse_section("assets", section, [&entries, &table](json const &sec) -> void {
            check_section(sec, "assets", {"textures"});
            if (!sec.contains("textures")) {
                return;
            }
            if (!sec.at("textures").is_array()) {
                throw std::runtime_error("textures must be an array");
            }
            for (auto const &item : sec.at("textures")) {
                entries.push_back(asset_entry_from_json(item));
            }
            table = engine::asset_table(std::move(entries)); // lève si doublon ou id 0
        });
        return table;
    }

    using section_parser = void (*)(json const &section, engine_config &cfg);

    struct section_entry {
        std::string_view name;
        section_parser parse;
    };

    //? Une ligne par section : son nom dans le JSON, et comment remplir engine_config.
    //? Ajouter une config = une fonction xxx_from_json + une ligne ici.
    constexpr std::array<section_entry, 4> SECTIONS{{
        {.name="physics", .parse=[](json const &section, engine_config &cfg) -> void { cfg.physics = physics_from_json(section); }},
        {.name="camera", .parse=[](json const &section, engine_config &cfg) -> void { cfg.camera = camera_from_json(section); }},
        {.name="input_bindings", .parse=[](json const &section, engine_config &cfg) -> void { cfg.input_bindings = input_bindings_from_json(section); }},
        {.name="assets", .parse=[](json const &section, engine_config &cfg) -> void { cfg.assets = assets_from_json(section); }},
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
