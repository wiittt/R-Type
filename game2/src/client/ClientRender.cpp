/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** ClientRender
*/

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "blastgrid/client/BlastClient.hpp"

namespace blastgrid {

using blastPacket::EntityInfo;
using blastPacket::EntityType;
using blastPacket::Phase;

namespace {

constexpr float HUD_MARGIN = 20.F;
constexpr float HUD_LINE = 26.F;
constexpr float HUD_PLAYER_GAP = 64.F;
constexpr unsigned int HUD_TEXT_SIZE = 22;
constexpr unsigned int HUD_SMALL_SIZE = 17;
constexpr unsigned int MESSAGE_SIZE = 40;
constexpr unsigned int COUNTDOWN_SIZE = 120;
constexpr float MARKER_SIZE = 7.F;
constexpr float MARKER_GAP = 10.F;
const sf::Color BACKGROUND(24, 26, 36);

std::string playerName(uint8_t slot)
{
    return "Player " + std::to_string(slot + 1);
}

}

sf::Color BlastClient::slotColor(uint8_t slot)
{
    static const std::array<sf::Color, blastPacket::MAX_PLAYERS> colors = {
        sf::Color(230, 80, 80), sf::Color(80, 150, 240), sf::Color(90, 200, 110), sf::Color(240, 200, 70),
    };

    return colors[slot % colors.size()];
}

void BlastClient::draw(float dt)
{
    sf::Vector2f screen{static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)};

    _window.clear(BACKGROUND);
    if (_connection == Connection::IN_ROOM && _snapshot) {
        float alpha = std::clamp(_sinceSnapshot.getElapsedTime().asSeconds() / SNAPSHOT_PERIOD, 0.F, 1.F);

        updateCamera(dt);
        _window.setView(letterboxed({_camera.center.x, _camera.center.y}, {_camera.size.x, _camera.size.y}));
        for (const draw_item &item : build_draw_list(_world, alpha))
            drawItem(item);
        drawMarker();
    }
    _window.setView(letterboxed(screen / 2.F, screen));
    drawHud();
    _window.display();
}

void BlastClient::updateCamera(float dt)
{
    vec2 grid{static_cast<float>(_snapshot->width) * blastPacket::TILE_SIZE,
        static_cast<float>(_snapshot->height) * blastPacket::TILE_SIZE};
    std::optional<engine::camera> target = engine::target_camera({engine::aabb{vec2{}, grid}}, _config.camera);

    if (!target)
        return;
    _camera = _hasCamera ? engine::update_camera(_camera, *target, _config.camera.follow_speed, dt) : *target;
    _hasCamera = true;
}

void BlastClient::drawItem(const draw_item &item)
{
    const component::sprite &look = item.sprite;
    bool mirrored = look.display_size.x < 0.F;
    sf::Vector2f size{std::abs(look.display_size.x), look.display_size.y};
    sf::Color color(look.color.r, look.color.g, look.color.b, look.color.a);
    auto found = _textures.find(look.texture_id);

    if (found == _textures.end()) {
        sf::RectangleShape shape(size);

        shape.setPosition({item.position.x, item.position.y});
        shape.setFillColor(color);
        _window.draw(shape);
        return;
    }
    const TextureInfo &info = found->second;
    int frame = static_cast<int>(_animationClock.getElapsedTime().asSeconds() / FRAME_DURATION) % info.frames;
    float scale = size.y / (info.bodyBottom - info.bodyTop);
    sf::Sprite sprite(info.texture);

    sprite.setTextureRect(sf::IntRect({frame * info.frameSize, 0}, {info.frameSize, info.frameSize}));
    sprite.setOrigin({info.bodyCenterX, info.bodyBottom});
    sprite.setScale({mirrored ? -scale : scale, scale});
    sprite.setPosition({item.position.x + size.x / 2.F, item.position.y + size.y});
    sprite.setColor(color);
    _window.draw(sprite);
}

void BlastClient::drawMarker()
{
    for (const EntityInfo &entity : _snapshot->entities) {
        if (entity.type != EntityType::PLAYER || entity.slot != _slot)
            continue;
        sf::CircleShape arrow(MARKER_SIZE, 3);

        arrow.setOrigin({MARKER_SIZE, MARKER_SIZE});
        arrow.setRotation(sf::degrees(180.F));
        arrow.setPosition({entity.x + blastPacket::TILE_SIZE / 2.F, entity.y - MARKER_GAP});
        arrow.setFillColor(slotColor(entity.slot));
        _window.draw(arrow);
    }
}

void BlastClient::drawHud()
{
    sf::Vector2f center{static_cast<float>(WINDOW_WIDTH) / 2.F, static_cast<float>(WINDOW_HEIGHT) / 2.F};
    std::string fps = std::to_string(static_cast<int>(std::lround(_metrics.rate("frame")))) + " FPS";

    drawText(fps, HUD_TEXT_SIZE, {static_cast<float>(WINDOW_WIDTH) - 110.F, HUD_MARGIN}, sf::Color(160, 160, 160), false);
    if (_connection != Connection::IN_ROOM) {
        drawText(_status, MESSAGE_SIZE, center, sf::Color::White, true);
        return;
    }
    if (!_snapshot) {
        drawText("Waiting for the server...", MESSAGE_SIZE, center, sf::Color::White, true);
        return;
    }
    const blastPacket::Snapshot &snapshot = *_snapshot;
    std::string header = snapshot.phase == Phase::WAITING ? "Waiting room" : "Round " + std::to_string(snapshot.round);
    std::vector<blastPacket::PlayerInfo> players = snapshot.players;
    float y = HUD_MARGIN + HUD_LINE + 10.F;

    drawText(header, HUD_TEXT_SIZE, {HUD_MARGIN, HUD_MARGIN}, sf::Color::White, false);
    std::sort(players.begin(), players.end(), [](const auto &lhs, const auto &rhs) { return lhs.slot < rhs.slot; });
    for (const blastPacket::PlayerInfo &player : players) {
        std::string name = "P" + std::to_string(player.slot + 1) + (player.slot == _slot ? " (you)" : "")
            + "   " + std::to_string(player.wins) + (player.wins == 1 ? " win" : " wins");
        std::string stats = player.alive != 0 ? "bombs " + std::to_string(player.bombs) + "  fire "
            + std::to_string(player.range) + "  speed " + std::to_string(player.speed) : "out";

        drawText(name, HUD_TEXT_SIZE, {HUD_MARGIN, y}, slotColor(player.slot), false);
        drawText(stats, HUD_SMALL_SIZE, {HUD_MARGIN, y + HUD_LINE}, sf::Color(200, 200, 200), false);
        y += HUD_PLAYER_GAP;
    }
    unsigned int size = snapshot.phase == Phase::COUNTDOWN ? COUNTDOWN_SIZE : MESSAGE_SIZE;

    drawText(phaseMessage(), size, center, sf::Color::White, true);
    for (const blastPacket::PlayerInfo &player : players) {
        if (player.slot == _slot && player.alive == 0 && snapshot.phase == Phase::PLAYING)
            drawText("You are out until the next round", HUD_TEXT_SIZE, {center.x, center.y + 2.F * HUD_LINE},
                sf::Color(220, 220, 220), true);
    }
}

std::string BlastClient::phaseMessage() const
{
    const blastPacket::Snapshot &snapshot = *_snapshot;
    bool draw = snapshot.winner == blastPacket::NO_SLOT;

    switch (snapshot.phase) {
        case Phase::WAITING:
            return _ready ? "Waiting for the other players..." : "Press Enter when you are ready";
        case Phase::COUNTDOWN:
            return std::to_string(snapshot.timeLeft);
        case Phase::ROUND_OVER:
            return draw ? "Draw!" : playerName(snapshot.winner) + " wins the round";
        case Phase::MATCH_OVER:
            return draw ? "The match is a draw" : playerName(snapshot.winner) + " wins the match!";
        case Phase::PLAYING:
            break;
    }
    return "";
}

void BlastClient::drawText(const std::string &text, unsigned int size, sf::Vector2f position, sf::Color color,
    bool centered)
{
    if (!_hasFont || text.empty())
        return;
    sf::Text label(_font, text, size);

    if (centered) {
        sf::FloatRect bounds = label.getLocalBounds();

        label.setOrigin(bounds.position + bounds.size / 2.F);
    }
    label.setPosition(position);
    label.setFillColor(color);
    label.setOutlineColor(sf::Color::Black);
    label.setOutlineThickness(centered ? 2.F : 0.F);
    _window.draw(label);
}

sf::View BlastClient::letterboxed(sf::Vector2f center, sf::Vector2f size) const
{
    sf::View view(center, size);
    sf::Vector2u window = _window.getSize();
    float windowRatio = static_cast<float>(window.x) / static_cast<float>(std::max(window.y, 1U));
    float viewRatio = size.x / size.y;

    if (windowRatio > viewRatio) {
        float width = viewRatio / windowRatio;

        view.setViewport(sf::FloatRect({(1.F - width) / 2.F, 0.F}, {width, 1.F}));
    } else {
        float height = windowRatio / viewRatio;

        view.setViewport(sf::FloatRect({0.F, (1.F - height) / 2.F}, {1.F, height}));
    }
    return view;
}

}
