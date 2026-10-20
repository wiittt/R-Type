/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** SpriteRenderer
*/

#include "client/SpriteRenderer.hpp"
#include <algorithm>

bool SpriteRenderer::load(const std::string &folder)
{
    // file of the animation of each state
    const std::map<EntityState, std::string> files = {
        {EntityState::IDLE, "idle"},
        {EntityState::RUN, "run"},
        {EntityState::JUMP, "jump"},
        {EntityState::ATTACK, "attack"},
        {EntityState::SPECIAL, "special"},
        {EntityState::HIT, "hit"},
    };

    for (const auto &[state, name] : files) {
        sf::Image image;
        sf::Texture texture;

        if (!image.loadFromFile(folder + "/" + name + ".png") || !texture.loadFromImage(image))
            continue;
        _frameSize = static_cast<float>(image.getSize().y);

        // the idle animation tells where the character is inside an image
        if (state == EntityState::IDLE)
            measureBody(image);
        _textures.emplace(state, std::move(texture));
    }

    // nothing measured the whole image is the character
    if (_bodyBottom <= _bodyTop) {
        _bodyCenterX = _frameSize / 2.f;
        _bodyTop = 0.f;
        _bodyBottom = _frameSize;
    }
    return !_textures.empty();
}

void SpriteRenderer::measureBody(const sf::Image &image)
{
    unsigned int size = image.getSize().y;
    unsigned int left = size;
    unsigned int right = 0;
    unsigned int top = size;
    unsigned int bottom = 0;

    // look for the visible pixels of the first image
    for (unsigned int y = 0; y < size; y++) {
        for (unsigned int x = 0; x < size; x++) {
            if (image.getPixel({x, y}).a == 0)
                continue;
            left = std::min(left, x);
            right = std::max(right, x);
            top = std::min(top, y);
            bottom = std::max(bottom, y);
        }
    }
    // empty image nothing to measure
    if (bottom < top)
        return;
    _bodyCenterX = (left + right + 1) / 2.f;
    _bodyTop = static_cast<float>(top);
    _bodyBottom = static_cast<float>(bottom + 1);
}

bool SpriteRenderer::drawPlayer(sf::RenderWindow &window, const EntityInfo &entity, sf::Color color)
{
    // the animation of the state or the idle one if there is none
    auto it = _textures.find(entity.state);
    if (it == _textures.end())
        it = _textures.find(EntityState::IDLE);
    if (it == _textures.end())
        return false;
    const sf::Texture &texture = it->second;

    // which image of the strip to show now
    int size = static_cast<int>(_frameSize);
    int count = static_cast<int>(texture.getSize().x) / size;
    int frame = static_cast<int>(_clock.getElapsedTime().asSeconds() / FRAME_DURATION) % count;

    sf::Sprite sprite(texture);
    sprite.setTextureRect(sf::IntRect({frame * size, 0}, {size, size}));

    // the character is as tall as the hitbox feet on its bottom turned to the left if needed
    float scale = entity.height / (_bodyBottom - _bodyTop);
    float flip = 1.f;
    if (entity.facingLeft)
        flip = -1.f;
    sprite.setOrigin({_bodyCenterX, _bodyBottom});
    sprite.setScale({scale * flip, scale});
    sprite.setPosition({entity.x + entity.width / 2.f, entity.y + entity.height});

    sprite.setColor(color);
    window.draw(sprite);
    return true;
}