/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** ScreenShake
*/

#pragma once

#include "client/client.hpp"
#include "engine/render/camera.hpp"

inline constexpr float SHAKE_HIT = 0.5f;
inline constexpr float SHAKE_BIG_HIT = 0.7f;
inline constexpr float SHAKE_KO = 1.f;

// damage taken in one snapshot that makes a big hit, in %
inline constexpr int BIG_HIT_DAMAGE = 8;

// the screen shakes when a player is hit or knocked out, computed by the engine
class ScreenShake {
public:
    // the server sends no hit event, so we compare two snapshots
    void onSnapshot(const Snapshot &before, const Snapshot &after);

    void update(float frameTime);

    // the camera moved by the shake, only the view moves so the camera never drifts
    engine::camera apply(const engine::camera &camera) const;

private:
    engine::shake_state _state;
    engine::shake_config _config;
};