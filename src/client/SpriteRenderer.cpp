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

    // fall: an animation without state in the protocol, used when a jumping character goes down
    sf::Texture fall;
    if (fall.loadFromFile(folder + "/fall.png"))
        _fall = std::move(fall);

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

bool SpriteRenderer::frameOf(const EntityInfo &entity, SpriteFrame &frame, bool falling) const
{
    // the animation of the state or the idle one if there is none
    auto it = _textures.find(entity.state);
    if (it == _textures.end())
        it = _textures.find(EntityState::IDLE);
    if (it == _textures.end() || _frameSize <= 0.f || _bodyBottom <= _bodyTop)
        return false;
    const sf::Texture *chosen = &it->second;

    // fall: going down in the air, with the fall animation instead of the jump one
    frame.falling = falling && entity.state == EntityState::JUMP && _fall.has_value();
    if (frame.falling)
        chosen = &*_fall;
    const sf::Texture &texture = *chosen;

    // which image of the strip to show now
    int size = static_cast<int>(_frameSize);
    int count = static_cast<int>(texture.getSize().x) / size;
    if (count <= 0)
        return false;
    int image = static_cast<int>(_clock.getElapsedTime().asSeconds() / FRAME_DURATION) % count;

    // the character is as tall as the hitbox, his feet in the middle of its bottom
    float scale = entity.height / (_bodyBottom - _bodyTop);
    float feetX = entity.x + entity.width / 2.f;
    float feetY = entity.y + entity.height;
    float bodyX = _bodyCenterX;

    // turned to the left the image is mirrored, so the body is at the other side of it
    if (entity.facingLeft)
        bodyX = _frameSize - _bodyCenterX;

    frame.texture = &texture;
    frame.state = it->first;
    frame.rect = sf::IntRect({image * size, 0}, {size, size});
    frame.topLeft = {feetX - bodyX * scale, feetY - _bodyBottom * scale};
    frame.size = {_frameSize * scale, _frameSize * scale};
    frame.flipped = entity.facingLeft != 0;
    return true;
}

bool SpriteRenderer::drawPlayer(sf::RenderWindow &window, const EntityInfo &entity, sf::Color color) const
{
    SpriteFrame frame;

    if (!frameOf(entity, frame))
        return false;

    sf::Sprite sprite(*frame.texture);
    sf::Vector2f position = frame.topLeft;
    float scaleX = frame.size.x / static_cast<float>(frame.rect.size.x);
    float scaleY = frame.size.y / static_cast<float>(frame.rect.size.y);

    // a negative scale mirrors the image to the left of its position, so it starts at the right edge
    if (frame.flipped) {
        scaleX = -scaleX;
        position.x += frame.size.x;
    }
    sprite.setTextureRect(frame.rect);
    sprite.setScale({scaleX, scaleY});
    sprite.setPosition(position);
    sprite.setColor(color);
    window.draw(sprite);
    return true;
}