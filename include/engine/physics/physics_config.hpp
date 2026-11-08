/*
** EPITECH PROJECT, 2026
** physics_config
** File description:
** the config for the physics 
*/

#ifndef PHYSICS_CONFIG_HPP_
    #define PHYSICS_CONFIG_HPP_

    #pragma once
    constexpr float GRAVITY = 2000;   // 60 Hz
    constexpr float MAX_FALL_SPEED = 3000; // px/s

    struct physics_config {
        float gravity = GRAVITY;         // px/s², vers le bas (+y)
        float max_fall_speed = MAX_FALL_SPEED;  // px/s
    };

#endif /* !PHYSICS_CONFIG_HPP_ */
