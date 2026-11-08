/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Background
*/

#include "client/Background.hpp"
#include <cmath>
#include <optional>
#include "client/Assets.hpp"
#include "client/client.hpp"

void Background::load(const engine::asset_table &assets)
{
    for (const LayerInfo &info : BACKGROUND_LAYERS) {
        std::optional<sf::Texture> texture = loadTexture(assets, info.asset, "this background layer is skipped");

        if (!texture)
            continue;
        texture->setRepeated(true);
        _layers.push_back({std::move(*texture), info.speed});
    }
}

void Background::draw(sf::RenderWindow &window) const
{
    float seconds = _clock.getElapsedTime().asSeconds();

    for (const Layer &layer : _layers) {
        sf::Vector2u size = layer.texture.getSize();
        sf::Sprite sprite(layer.texture);
        int offset = static_cast<int>(std::fmod(seconds * layer.speed, static_cast<float>(size.x)));

        sprite.setTextureRect(sf::IntRect({offset, 0}, {static_cast<int>(size.x), static_cast<int>(size.y)}));
        sprite.setScale({static_cast<float>(WIDTH) / size.x, static_cast<float>(HEIGHT) / size.y});
        window.draw(sprite);
    }
}