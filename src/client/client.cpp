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
}

int main()
{
    // create the window
    sf::RenderWindow window(sf::VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}), "Super Smash Type Ultimate");
    window.setFramerateLimit(60);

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

        // clear then show the frame
        window.clear(sf::Color(20, 20, 40));
        window.display();
    }
    return 0;
}