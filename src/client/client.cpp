/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** client
*/

#include <SFML/Graphics.hpp>
#include <optional>

namespace {
// size of the window in pixels
constexpr unsigned int WINDOW_WIDTH = 1280;
constexpr unsigned int WINDOW_HEIGHT = 720;

// height of the ground band at the bottom
constexpr float GROUND_HEIGHT = 80.f;

// size of the player rectangle
constexpr float PLAYER_WIDTH = 50.f;
constexpr float PLAYER_HEIGHT = 80.f;
}

int main()
{
    // create the window
    sf::RenderWindow window(sf::VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}), "Super Smash Type Ultimate");
    window.setFramerateLimit(60);

    // grey ground as wide as the window
    sf::RectangleShape ground({static_cast<float>(WINDOW_WIDTH), GROUND_HEIGHT});
    ground.setPosition({0.f, WINDOW_HEIGHT - GROUND_HEIGHT});
    ground.setFillColor(sf::Color(90, 90, 90));

    // red player in the middle standing on the ground
    sf::RectangleShape player({PLAYER_WIDTH, PLAYER_HEIGHT});
    player.setFillColor(sf::Color::Red);
    player.setPosition({
        (WINDOW_WIDTH - PLAYER_WIDTH) / 2.f,
        WINDOW_HEIGHT - GROUND_HEIGHT - PLAYER_HEIGHT
    });

    // the clock gives the time between two frames
    sf::Clock clock;

    // main loop runs once per frame
    while (window.isOpen()) {
        // time since the last frame in seconds
        [[maybe_unused]] const float dt = clock.restart().asSeconds();

        // close the window when asked
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();
        }

        // clear then draw then show the frame
        window.clear(sf::Color(20, 20, 40));
        window.draw(ground);
        window.draw(player);
        window.display();
    }
    return 0;
}