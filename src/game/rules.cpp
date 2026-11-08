/*
** EPITECH PROJECT, 2026
** rules
** File description:
** open a json file and fill the match rules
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
#include "game/rules.hpp"

using json = nlohmann::json;

namespace {
    constexpr std::array<std::string_view, 5> KEYS{"arena", "gravity", "lives", "mode", "time_limit"};

    // Si la clé existe, écrase "target" (nombre fini entre min et max). Sinon la valeur par défaut reste.
    void read_float(json const &root, std::string const &key, float min, float max, float &target)
    {
        if (!root.contains(key))
            return;
        if (!root.at(key).is_number())
            throw std::runtime_error(key + " must be a number");
        float const value = root.at(key).get<float>();

        if (!std::isfinite(value) || value < min || value > max)
            throw std::runtime_error(key + " must be between " + std::to_string(static_cast<int>(min))
                + " and " + std::to_string(static_cast<int>(max)));
        target = value;
    }

    void read_lives(json const &root, int &target)
    {
        if (!root.contains("lives"))
            return;
        if (!root.at("lives").is_number_integer())
            throw std::runtime_error("lives must be an integer");
        auto const value = root.at("lives").get<long long>();

        if (value < 1 || value > MAX_LIVES)
            throw std::runtime_error("lives must be between 1 and " + std::to_string(MAX_LIVES));
        target = static_cast<int>(value);
    }

    void read_mode(json const &root, match_end &target)
    {
        if (!root.contains("mode"))
            return;
        if (!root.at("mode").is_string())
            throw std::runtime_error("mode must be \"lives\" or \"timer\"");
        auto const value = root.at("mode").get<std::string>();

        if (value == "lives")
            target = match_end::LIVES;
        else if (value == "timer")
            target = match_end::TIMER;
        else
            throw std::runtime_error("mode must be \"lives\" or \"timer\", not \"" + value + "\"");
    }

    void read_arena(json const &root, std::string &target)
    {
        if (!root.contains("arena"))
            return;
        std::string names;

        for (auto const &arena : ARENAS)
            names += (names.empty() ? "\"" : ", \"") + std::string(arena.name) + "\"";
        if (!root.at("arena").is_string())
            throw std::runtime_error("arena must be one of " + names);
        auto const value = root.at("arena").get<std::string>();

        if (find_arena(value) == nullptr)
            throw std::runtime_error("arena must be one of " + names + ", not \"" + value + "\"");
        target = value;
    }
}

auto rules_loader::parse_rules(std::string const &text) -> game_rules
{
    game_rules rules;

    try {
        json const root = json::parse(text);

        if (!root.is_object())
            throw std::runtime_error("rules root must be an object");
        for (auto const &entry : root.items()) {
            if (std::find(KEYS.begin(), KEYS.end(), entry.key()) == KEYS.end())
                throw std::runtime_error("unknown rule: " + entry.key());
        }
        read_float(root, "gravity", 0.F, MAX_GRAVITY, rules.gravity);
        read_lives(root, rules.lives);
        read_mode(root, rules.end);
        read_float(root, "time_limit", MIN_TIME_LIMIT, MAX_TIME_LIMIT, rules.time_limit);
        read_arena(root, rules.arena);
    } catch (json::exception const &e) {
        throw std::runtime_error("Failed to parse rules: " + std::string(e.what()));
    } catch (std::runtime_error const &e) {
        throw std::runtime_error("Failed to parse rules: " + std::string(e.what()));
    }
    return rules;
}

auto rules_loader::load_rules(std::string const &path) -> game_rules
{
    std::ifstream ifs(path);

    if (ifs.fail())
        throw std::runtime_error("Failed to open rules file: " + path);
    std::string const text((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());

    return parse_rules(text);
}
