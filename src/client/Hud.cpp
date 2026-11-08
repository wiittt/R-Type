/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Hud
*/

#include "client/Hud.hpp"

Hud::Hud(const sf::Font &font) : _font(font)
{
}

void Hud::draw(sf::RenderWindow &window, const std::vector<PlayerHudInfo> &players) const
{
    // size of the HUD view, not of the window in pixels
    sf::Vector2f size = window.getView().getSize();
    float spacing = size.x / static_cast<float>(players.size() + 1);
    float centerY = CARD_MARGIN_TOP + CARD_HEIGHT / 2.f;

    // cards are spread evenly across the top of the window
    for (std::size_t i = 0; i < players.size(); i++) {
        sf::Vector2f center = {spacing * (i + 1), centerY};
        drawPlayerCard(window, players[i], center);
    }
}

void Hud::drawPlayerCard(sf::RenderWindow &window, const PlayerHudInfo &player, sf::Vector2f center) const
{
    sf::Vector2f topLeft = {center.x - CARD_WIDTH / 2.f, center.y - CARD_HEIGHT / 2.f};

    // dark background with a border in the player color
    sf::RectangleShape card({CARD_WIDTH, CARD_HEIGHT});
    card.setPosition(topLeft);
    card.setFillColor(sf::Color(0, 0, 0, 150));
    card.setOutlineColor(player.color);
    card.setOutlineThickness(3.f);
    window.draw(card);

    // player name at the top left
    sf::Text name(_font, player.name, 20);
    name.setFillColor(player.color);
    name.setPosition({topLeft.x + CARD_PADDING, topLeft.y + 6.f});
    window.draw(name);

    // items: the icon of the item he holds, so everybody knows he can throw a bomb
    if (player.heldItem != nullptr) {
        sf::Sprite icon(*player.heldItem);
        sf::Vector2f size(player.heldItem->getSize());

        icon.setScale({HELD_ITEM_SIZE / size.x, HELD_ITEM_SIZE / size.y});
        icon.setPosition({topLeft.x + CARD_WIDTH - CARD_PADDING - HELD_ITEM_SIZE, topLeft.y + 6.f});
        window.draw(icon);
    }

    // big damage percent in the middle
    drawCenteredText(window, std::to_string(player.percent) + "%", 44,
        sf::Color::White, {center.x, center.y + 2.f});

    // one small square per life left, at the bottom of the card
    float livesWidth = player.lives * LIFE_SIZE + (player.lives - 1) * LIFE_GAP;
    float startX = center.x - livesWidth / 2.f;
    float lifeY = topLeft.y + CARD_HEIGHT - LIFE_SIZE - 10.f;
    for (int i = 0; i < player.lives; i++) {
        sf::RectangleShape life({LIFE_SIZE, LIFE_SIZE});
        life.setPosition({startX + i * (LIFE_SIZE + LIFE_GAP), lifeY});
        life.setFillColor(player.color);
        window.draw(life);
    }
}

void Hud::drawTimer(sf::RenderWindow &window, int seconds) const
{
    sf::Vector2f size = window.getView().getSize();
    std::string zero = "";
    sf::Color color = sf::Color::White;

    // 1:05 and not 1:5
    if (seconds % 60 < 10)
        zero = "0";
    std::string text = std::to_string(seconds / 60) + ":" + zero + std::to_string(seconds % 60);

    // red at the end of the match
    if (seconds <= TIMER_WARNING)
        color = sf::Color::Red;

    drawCenteredText(window, text, TIMER_TEXT_SIZE, color,
        {size.x / 2.f, CARD_MARGIN_TOP + CARD_HEIGHT + TIMER_MARGIN_TOP});
}

void Hud::drawCountdown(sf::RenderWindow &window, int seconds) const
{
    sf::Vector2f size = window.getView().getSize();

    drawCenteredText(window, std::to_string(seconds), COUNTDOWN_TEXT_SIZE, sf::Color::White, size / 2.f);
}

void Hud::drawMessage(sf::RenderWindow &window, const std::string &title,
    const std::string &subtitle, sf::Color color) const
{
    sf::Vector2f size = window.getView().getSize();

    // dark layer over the whole game
    sf::RectangleShape overlay(size);
    overlay.setFillColor(sf::Color(0, 0, 0, 170));
    window.draw(overlay);

    drawCenteredText(window, title, 56, color, {size.x / 2.f, size.y / 2.f - 40.f});
    if (!subtitle.empty())
        drawCenteredText(window, subtitle, 28, sf::Color::White, {size.x / 2.f, size.y / 2.f + 40.f});
}

void Hud::drawCenteredText(sf::RenderWindow &window, const std::string &message,
    unsigned int size, sf::Color color, sf::Vector2f center) const
{
    sf::Text text(_font, message, size);
    text.setFillColor(color);

    // the middle of the text is placed on the given point
    sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin(bounds.position + bounds.size / 2.f);
    text.setPosition(center);
    window.draw(text);
}