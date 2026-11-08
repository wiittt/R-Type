/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Hud
*/

#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

inline constexpr float CARD_WIDTH = 220.f;
inline constexpr float CARD_HEIGHT = 110.f;
inline constexpr float CARD_MARGIN_TOP = 20.f;
inline constexpr float CARD_PADDING = 12.f;

inline constexpr float LIFE_SIZE = 14.f;
inline constexpr float LIFE_GAP = 6.f;

// icon of the held item, top right of the card
inline constexpr float HELD_ITEM_SIZE = 28.f;

inline constexpr unsigned int TIMER_TEXT_SIZE = 36;
inline constexpr float TIMER_MARGIN_TOP = 40.f;
inline constexpr int TIMER_WARNING = 10;  // last seconds shown in red
inline constexpr unsigned int COUNTDOWN_TEXT_SIZE = 120;

struct PlayerHudInfo {
    std::string name;
    int percent = 0;
    int lives = 0;
    sf::Color color = sf::Color::White;
    const sf::Texture *heldItem = nullptr;  // nullptr if he holds nothing
};

class Hud {
public:
    explicit Hud(const sf::Font &font);

    // one card per player at the top of the screen
    void draw(sf::RenderWindow &window, const std::vector<PlayerHudInfo> &players) const;

    // time left in minutes and seconds, under the cards
    void drawTimer(sf::RenderWindow &window, int seconds) const;

    // big 3, 2, 1 before the fight
    void drawCountdown(sf::RenderWindow &window, int seconds) const;

    // dark screen with a big title, the subtitle is optional
    void drawMessage(sf::RenderWindow &window, const std::string &title,
        const std::string &subtitle, sf::Color color) const;

    // the middle of the text goes on center
    void drawCenteredText(sf::RenderWindow &window, const std::string &message,
        unsigned int size, sf::Color color, sf::Vector2f center) const;

private:
    void drawPlayerCard(sf::RenderWindow &window, const PlayerHudInfo &player, sf::Vector2f center) const;

    const sf::Font &_font;
};