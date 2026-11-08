/*
** EPITECH PROJECT, 2026
** items_config
** File description:
** open a json file and fill the items config
*/

#include <fstream>
#include <iterator>
#include <array>
#include <set>
#include <string_view>
#include <stdexcept>
#include <string>
#include "engine/config/json_helpers.hpp"
#include "game/items_config.hpp"

using json = nlohmann::json;
using engine::json_util::check_section;
using engine::json_util::parse_section;
using engine::json_util::read_float;
using engine::json_util::read_int;
using engine::json_util::read_string;

namespace {
    void spawn_from_json(json const &section, item_spawn_config &cfg)
    {
        check_section(section, "spawn", {"interval_min", "interval_max", "max_active", "lifetime"});
        read_float(section, "interval_min", cfg.interval_min);
        read_float(section, "interval_max", cfg.interval_max);
        read_int(section, "max_active", cfg.max_active);
        read_float(section, "lifetime", cfg.lifetime);
        if (cfg.interval_min <= 0.F || cfg.interval_min > MAX_ITEM_INTERVAL) {
            throw std::runtime_error("interval_min must be > 0 and <= " + std::to_string(static_cast<int>(MAX_ITEM_INTERVAL)));
        }
        if (cfg.interval_max < cfg.interval_min || cfg.interval_max > MAX_ITEM_INTERVAL) {
            throw std::runtime_error("interval_max must be between interval_min and " + std::to_string(static_cast<int>(MAX_ITEM_INTERVAL)));
        }
        if (cfg.max_active < 1 || cfg.max_active > MAX_ITEM_ACTIVE) {
            throw std::runtime_error("max_active must be between 1 and " + std::to_string(MAX_ITEM_ACTIVE));
        }
        if (cfg.lifetime <= 0.F || cfg.lifetime > MAX_ITEM_LIFETIME) {
            throw std::runtime_error("lifetime must be > 0 and <= " + std::to_string(static_cast<int>(MAX_ITEM_LIFETIME)));
        }
    }

    auto effect_from_string(std::string const &text) -> component::item_effect
    {
        if (text == "heal") {
            return component::item_effect::HEAL;
        }
        if (text == "speed") {
            return component::item_effect::SPEED;
        }
        if (text == "jump") {
            return component::item_effect::JUMP;
        }
        if (text == "bomb") {
            return component::item_effect::BOMB;
        }
        throw std::runtime_error("effect must be \"heal\", \"speed\", \"jump\" or \"bomb\", not \"" + text + "\"");
    }

    constexpr std::array<std::string_view, 7> BOMB_KEYS{"throw_speed", "radius", "damage", "knockback",
        "knockback_scale", "bounce", "fuse"};

    void read_bomb(json const &item, bomb_params &bomb)
    {
        read_float(item, "throw_speed", bomb.throw_speed);
        read_float(item, "radius", bomb.radius);
        read_float(item, "damage", bomb.damage);
        read_float(item, "knockback", bomb.knockback);
        read_float(item, "knockback_scale", bomb.knockback_scale);
        read_float(item, "bounce", bomb.bounce);
        read_float(item, "fuse", bomb.fuse);
        if (bomb.throw_speed <= 0.F || bomb.throw_speed > MAX_BOMB_THROW_SPEED) {
            throw std::runtime_error("throw_speed must be > 0 and <= " + std::to_string(static_cast<int>(MAX_BOMB_THROW_SPEED)));
        }
        if (bomb.radius <= 0.F || bomb.radius > MAX_BOMB_RADIUS) {
            throw std::runtime_error("radius must be > 0 and <= " + std::to_string(static_cast<int>(MAX_BOMB_RADIUS)));
        }
        if (bomb.damage < 0.F || bomb.damage > MAX_BOMB_DAMAGE) {
            throw std::runtime_error("damage must be between 0 and " + std::to_string(static_cast<int>(MAX_BOMB_DAMAGE)));
        }
        if (bomb.knockback < 0.F || bomb.knockback > MAX_BOMB_KNOCKBACK) {
            throw std::runtime_error("knockback must be between 0 and " + std::to_string(static_cast<int>(MAX_BOMB_KNOCKBACK)));
        }
        if (bomb.knockback_scale < 0.F || bomb.knockback_scale > MAX_BOMB_KNOCKBACK_SCALE) {
            throw std::runtime_error("knockback_scale must be between 0 and " + std::to_string(static_cast<int>(MAX_BOMB_KNOCKBACK_SCALE)));
        }
        if (bomb.bounce < 0.F || bomb.bounce > 1.F) {
            throw std::runtime_error("bounce must be between 0 and 1");
        }
        if (bomb.fuse <= 0.F || bomb.fuse > MAX_BOMB_FUSE) {
            throw std::runtime_error("fuse must be > 0 and <= " + std::to_string(static_cast<int>(MAX_BOMB_FUSE)));
        }
    }

    void check_effect_values(item_definition const &def)
    {
        if (def.effect == component::item_effect::BOMB) {
            return;
        }
        if (def.effect == component::item_effect::HEAL) {
            if (def.value <= 0.F || def.value > MAX_HEAL) {
                throw std::runtime_error("heal value must be > 0 and <= " + std::to_string(static_cast<int>(MAX_HEAL)));
            }
            return;
        }
        if (def.value <= 1.F || def.value > MAX_BOOST_MULTIPLIER) {
            throw std::runtime_error("boost value (multiplier) must be > 1 and <= " + std::to_string(static_cast<int>(MAX_BOOST_MULTIPLIER)));
        }
        if (def.duration <= 0.F || def.duration > MAX_BOOST_DURATION) {
            throw std::runtime_error("boost duration must be > 0 and <= " + std::to_string(static_cast<int>(MAX_BOOST_DURATION)));
        }
    }

    auto definition_from_json(json const &item) -> item_definition
    {
        item_definition def;
        std::string effect;

        check_section(item, "item", {"name", "effect", "value", "duration", "texture", "width", "height", "weight",
            "throw_speed", "radius", "damage", "knockback", "knockback_scale", "bounce", "fuse"});
        read_string(item, "name", def.name);
        read_string(item, "effect", effect);
        read_string(item, "texture", def.texture);
        read_float(item, "value", def.value);
        read_float(item, "duration", def.duration);
        read_float(item, "width", def.width);
        read_float(item, "height", def.height);
        read_float(item, "weight", def.weight);
        if (def.name.empty()) {
            throw std::runtime_error("item name is required");
        }
        if (!item.contains("effect")) {
            throw std::runtime_error("item " + def.name + " needs an effect");
        }
        def.effect = effect_from_string(effect);
        check_effect_values(def);
        if (def.effect == component::item_effect::BOMB) {
            read_bomb(item, def.bomb);
        } else {
            for (auto const key : BOMB_KEYS) {
                if (item.contains(std::string(key))) {
                    throw std::runtime_error(std::string(key) + " is only valid for a bomb");
                }
            }
        }
        if (def.width <= 0.F || def.height <= 0.F || def.width > MAX_ITEM_SIZE || def.height > MAX_ITEM_SIZE) {
            throw std::runtime_error("item size must be > 0 and <= " + std::to_string(static_cast<int>(MAX_ITEM_SIZE)));
        }
        if (def.weight <= 0.F) {
            throw std::runtime_error("weight must be > 0");
        }
        return def;
    }

    void fill_items(json const &root, items_config &cfg)
    {
        check_section(root, "items", {"spawn", "items"});
        if (root.contains("spawn")) {
            spawn_from_json(root.at("spawn"), cfg.spawn);
        }
        if (!root.contains("items")) {
            return;
        }
        if (!root.at("items").is_array()) {
            throw std::runtime_error("items must be an array");
        }
        std::set<std::string> names;
        for (auto const &item : root.at("items")) {
            cfg.items.push_back(definition_from_json(item));
            if (!names.insert(cfg.items.back().name).second) {
                throw std::runtime_error("duplicate item name: " + cfg.items.back().name);
            }
        }
        if (cfg.items.size() > MAX_ITEM_DEFINITIONS) {
            throw std::runtime_error("too many items (max " + std::to_string(MAX_ITEM_DEFINITIONS) + ")");
        }
    }
}

auto items_loader::parse_items(std::string const &text) -> items_config
{
    items_config cfg;

    try {
        json const root = json::parse(text);

        parse_section("items", root, [&cfg](json const &sec) -> void { fill_items(sec, cfg); });
    } catch (json::exception const &e) {
        throw std::runtime_error("Failed to parse items: " + std::string(e.what()));
    }
    return cfg;
}

auto items_loader::load_items(std::string const &path) -> items_config
{
    std::ifstream ifs(path);

    if (ifs.fail()) {
        throw std::runtime_error("Failed to open items file: " + path);
    }
    std::string const text((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());

    return parse_items(text);
}
