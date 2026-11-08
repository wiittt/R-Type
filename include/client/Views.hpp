/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Views
*/

#pragma once

#include <SFML/Graphics.hpp>
#include "client/client.hpp"
#include "engine/render/camera.hpp"

// the whole arena, same size as on the server
inline const engine::camera FULL_ARENA{
    vec2{WIDTH / 2.f, HEIGHT / 2.f}, vec2{static_cast<float>(WIDTH), static_cast<float>(HEIGHT)}};

// frames every character like in Smash, the whole arena if nobody is there
engine::camera cameraTarget(const Snapshot &snapshot, const engine::camera_config &config);

// keeps the shape of the game, with black bars if the window has another shape
sf::View gameView(sf::Vector2u windowSize, const engine::camera &camera);

// the HUD fills the whole window without being stretched
sf::View hudView(sf::Vector2u windowSize);