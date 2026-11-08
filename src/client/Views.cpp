/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Views
*/

#include "client/Views.hpp"
#include <algorithm>
#include <optional>
#include <vector>

engine::camera cameraTarget(const Snapshot &snapshot, const engine::camera_config &config)
{
    std::vector<engine::aabb> players;

    for (const EntityInfo &entity : snapshot.entities) {
        if (entity.type != EntityType::PLAYER)
            continue;
        vec2 topLeft{entity.x, entity.y};
        vec2 size{static_cast<float>(entity.width), static_cast<float>(entity.height)};
        players.push_back(engine::aabb{topLeft, topLeft + size});
    }
    std::optional<engine::camera> target = engine::target_camera(players, config);
    if (!target)
        return FULL_ARENA;
    return *target;
}

sf::View gameView(sf::Vector2u windowSize, const engine::camera &camera)
{
    sf::View view({camera.center.x, camera.center.y}, {camera.size.x, camera.size.y});

    if (windowSize.x == 0 || windowSize.y == 0)
        return view;
    float windowRatio = static_cast<float>(windowSize.x) / windowSize.y;
    float gameRatio = static_cast<float>(WIDTH) / HEIGHT;

    if (windowRatio > gameRatio) {
        // window too wide: bars on the left and the right
        float width = gameRatio / windowRatio;
        view.setViewport(sf::FloatRect({(1.f - width) / 2.f, 0.f}, {width, 1.f}));
    } else {
        // window too tall: bars at the top and the bottom
        float height = windowRatio / gameRatio;
        view.setViewport(sf::FloatRect({0.f, (1.f - height) / 2.f}, {1.f, height}));
    }
    return view;
}

sf::View hudView(sf::Vector2u windowSize)
{
    sf::Vector2f size(windowSize);

    if (size.x == 0 || size.y == 0)
        return sf::View(sf::FloatRect({0.f, 0.f}, {static_cast<float>(WIDTH), static_cast<float>(HEIGHT)}));
    float scale = std::min(size.x / WIDTH, size.y / HEIGHT);
    return sf::View(sf::FloatRect({0.f, 0.f}, size / scale));
}