/*
** EPITECH PROJECT, 2026
** config_loader
** File description:
** load a config from a json file
*/

#ifndef CONFIG_LOADER_HPP_
    #define CONFIG_LOADER_HPP_

    #include "engine/assets/asset_table.hpp"
    #include "engine/physics/physics_config.hpp"
    #include "engine/render/camera.hpp"
    #include <map>
    #include <string>

//! Touches par action ("left" -> "Q"). Noms en texte : le moteur ne connaît pas SFML,
//! c'est le client qui les convertit. Vide = le client garde ses touches par défaut.
struct input_bindings_config {
    std::map<std::string, std::string> keys;
};

//! Une struct par section du fichier de config.
struct engine_config {
    physics_config physics;
    engine::camera_config camera;
    input_bindings_config input_bindings;
    engine::asset_table assets;
};

class config_loader {
    public:
        static auto parse_config(std::string const &text) -> engine_config;
        static auto load_config(std::string const &path) -> engine_config;
};

#endif /* !CONFIG_LOADER_HPP_ */
