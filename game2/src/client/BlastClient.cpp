/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** BlastClient
*/

#include "blastgrid/client/BlastClient.hpp"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include "engine/ecs/systems.hpp"

namespace blastgrid {

using blastPacket::OpCode;
using blastPacket::Phase;

namespace {

constexpr const char *FONT_PATH = "assets/fonts/DejaVuSans.ttf";

struct Body {
    float centerX = 0.F;
    float top = 0.F;
    float bottom = 0.F;
};

Body measureBody(const sf::Image &image, unsigned int frameSize)
{
    unsigned int left = frameSize;
    unsigned int right = 0;
    unsigned int top = frameSize;
    unsigned int bottom = 0;

    for (unsigned int y = 0; y < frameSize; ++y) {
        for (unsigned int x = 0; x < frameSize; ++x) {
            if (image.getPixel({x, y}).a == 0)
                continue;
            left = std::min(left, x);
            right = std::max(right, x);
            top = std::min(top, y);
            bottom = std::max(bottom, y);
        }
    }
    if (bottom < top)
        return Body{static_cast<float>(frameSize) / 2.F, 0.F, static_cast<float>(frameSize)};
    return Body{static_cast<float>(left + right + 1) / 2.F, static_cast<float>(top), static_cast<float>(bottom + 1)};
}

std::optional<sf::Keyboard::Key> keyFromName(const std::string &name)
{
    static const std::map<std::string, sf::Keyboard::Key> named = {
        {"Left", sf::Keyboard::Key::Left}, {"Right", sf::Keyboard::Key::Right},
        {"Up", sf::Keyboard::Key::Up}, {"Down", sf::Keyboard::Key::Down},
        {"Space", sf::Keyboard::Key::Space}, {"Enter", sf::Keyboard::Key::Enter},
        {"LShift", sf::Keyboard::Key::LShift}, {"RShift", sf::Keyboard::Key::RShift},
        {"LControl", sf::Keyboard::Key::LControl}, {"RControl", sf::Keyboard::Key::RControl},
    };

    if (name.size() == 1 && std::isalpha(static_cast<unsigned char>(name[0]))) {
        int offset = std::toupper(static_cast<unsigned char>(name[0])) - 'A';

        return static_cast<sf::Keyboard::Key>(static_cast<int>(sf::Keyboard::Key::A) + offset);
    }
    auto found = named.find(name);

    if (found == named.end())
        return std::nullopt;
    return found->second;
}

}

BlastClient::BlastClient(std::string host, unsigned short port, const engine_config &config)
    : _host(std::move(host)), _port(port), _config(config),
      _window(sf::VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}), "Blast Grid")
{
    _window.setFramerateLimit(FRAMERATE);
    if (!_network.connect(_host, _port))
        throw std::runtime_error("cannot reach " + _host + ":" + std::to_string(_port));
    register_engine_components(_world);
    _hasFont = std::filesystem::exists(FONT_PATH) && _font.openFromFile(FONT_PATH);
    if (!_hasFont)
        std::cerr << "No font at " << FONT_PATH << ", no text is shown\n";
    loadTextures();
    loadKeys();
    loadSounds();
    _status = "Connecting to " + _host + ":" + std::to_string(_port) + "...";
}

void BlastClient::loadTextures()
{
    std::map<std::string, Body> idleBodies;
    std::map<std::uint32_t, std::string> characters;

    for (const engine::asset_entry &entry : _config.assets.entries()) {
        sf::Image image;
        TextureInfo info;

        if (!std::filesystem::exists(entry.path) || !image.loadFromFile(entry.path)
            || !info.texture.loadFromImage(image) || image.getSize().y == 0) {
            std::cerr << "No texture at " << entry.path << ", a rectangle is drawn instead\n";
            continue;
        }
        unsigned int frameSize = image.getSize().y;
        Body body = measureBody(image, frameSize);
        std::string character = entry.name.substr(0, entry.name.find('_'));

        info.frameSize = static_cast<int>(frameSize);
        info.frames = std::max(1, static_cast<int>(image.getSize().x / frameSize));
        info.bodyCenterX = body.centerX;
        info.bodyTop = body.top;
        info.bodyBottom = body.bottom;
        if (entry.name == character + "_idle")
            idleBodies[character] = body;
        characters[entry.id] = character;
        _textures.emplace(entry.id, std::move(info));
    }
    for (auto &[id, info] : _textures) {
        auto idle = idleBodies.find(characters[id]);

        if (idle == idleBodies.end())
            continue;
        info.bodyCenterX = idle->second.centerX;
        info.bodyTop = idle->second.top;
        info.bodyBottom = idle->second.bottom;
    }
}

void BlastClient::loadKeys()
{
    static const std::map<std::string, std::string> configActions = {
        {"left", "left"}, {"right", "right"}, {"down", "down"}, {"jump", "up"}, {"attack", "bomb"},
    };

    _keys = {
        {"left", sf::Keyboard::Key::Left},
        {"right", sf::Keyboard::Key::Right},
        {"up", sf::Keyboard::Key::Up},
        {"down", sf::Keyboard::Key::Down},
        {"bomb", sf::Keyboard::Key::Space},
    };
    for (const auto &[configAction, name] : _config.input_bindings.keys) {
        auto action = configActions.find(configAction);

        if (action == configActions.end())
            continue;
        std::optional<sf::Keyboard::Key> key = keyFromName(name);

        if (key)
            _keys[action->second] = *key;
        else
            std::cerr << "Unknown key \"" << name << "\" for " << configAction << ", the default one is kept\n";
    }
}

void BlastClient::run()
{
    sf::Clock frameClock;

    while (_window.isOpen()) {
        engine::scoped_timer frame(_metrics, "frame");
        float dt = frameClock.restart().asSeconds();

        handleEvents();
        handlePackets();
        updateConnection(dt);
        if (_connection == Connection::IN_ROOM)
            sendMessage(OpCode::PLAYER_INPUT, readButtons());
        draw(dt);
    }
    sendMessage(OpCode::DISCONNECT);
    _network.close();
}

void BlastClient::handleEvents()
{
    while (const std::optional event = _window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            _window.close();
            continue;
        }
        const auto *key = event->getIf<sf::Event::KeyPressed>();

        if (key == nullptr)
            continue;
        if (key->code == sf::Keyboard::Key::Escape)
            _window.close();
        bool canReady = _connection == Connection::IN_ROOM && _snapshot && _snapshot->phase == Phase::WAITING;

        if (key->code == sf::Keyboard::Key::Enter && canReady && !_ready) {
            _ready = true;
            sendMessage(OpCode::PLAYER_READY);
            _retryTimer = RETRY_DELAY;
        }
    }
}

uint8_t BlastClient::readButtons() const
{
    static const std::map<std::string, uint8_t> buttons = {
        {"left", blastPacket::Button::LEFT}, {"right", blastPacket::Button::RIGHT},
        {"up", blastPacket::Button::UP}, {"down", blastPacket::Button::DOWN},
        {"bomb", blastPacket::Button::BOMB},
    };
    uint8_t held = 0;

    if (!_window.hasFocus())
        return held;
    for (const auto &[action, button] : buttons) {
        if (sf::Keyboard::isKeyPressed(_keys.at(action)))
            held |= button;
    }
    return held;
}

}
