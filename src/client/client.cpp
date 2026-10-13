/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** client
*/

#include <SFML/Graphics.hpp>

// size of the window
const int WIDTH = 1280;
const int HEIGHT = 720;

// size of the ground and the player
const float GROUND_HEIGHT = 80.f;
const float PLAYER_WIDTH = 50.f;
const float PLAYER_HEIGHT = 80.f;

// player speed in pixels per second
const float SPEED = 400.f;

int main()
{
    sf::RenderWindow window(sf::VideoMode({WIDTH, HEIGHT}), "Super Smash Type Ultimate");
    window.setFramerateLimit(60);

    // grey ground at the bottom
    sf::RectangleShape ground({WIDTH, GROUND_HEIGHT});
    ground.setPosition({0.f, HEIGHT - GROUND_HEIGHT});
    ground.setFillColor(sf::Color(90, 90, 90));

    // red player in the middle on the ground
    sf::RectangleShape player({PLAYER_WIDTH, PLAYER_HEIGHT});
    player.setFillColor(sf::Color::Red);
    player.setPosition({(WIDTH - PLAYER_WIDTH) / 2, HEIGHT - GROUND_HEIGHT - PLAYER_HEIGHT});

    // the clock gives the time of each frame
    sf::Clock clock;

    while (window.isOpen()) {
        // time since the last frame in seconds
        float dt = clock.restart().asSeconds();

        // close the window when asked
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();
        }

        // move left or right with arrows or Q and D
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)
            || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Q))
            player.move({-SPEED * dt, 0.f});
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)
            || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D))
            player.move({SPEED * dt, 0.f});

        // do not leave the window
        sf::Vector2f pos = player.getPosition();
        if (pos.x < 0)
            pos.x = 0;
        if (pos.x > WIDTH - PLAYER_WIDTH)
            pos.x = WIDTH - PLAYER_WIDTH;
        player.setPosition(pos);

        // draw everything
        window.clear(sf::Color(20, 20, 40));
        window.draw(ground);
        window.draw(player);
        window.display();
    }
    return 0;
}