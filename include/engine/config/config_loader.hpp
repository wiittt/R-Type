/*
** EPITECH PROJECT, 2026
** config_loader
** File description:
** load a config from a json file
*/

#ifndef CONFIG_LOADER_HPP_
    #define CONFIG_LOADER_HPP_

    #include "engine/physics/physics_config.hpp"
    #include <string>

//! Une struct par section du fichier de config.
struct engine_config {
    physics_config physics;
};

class config_loader {
    public:
        static auto parse_config(std::string const &text) -> engine_config;
        static auto load_config(std::string const &path) -> engine_config;
};

#endif /* !CONFIG_LOADER_HPP_ */
