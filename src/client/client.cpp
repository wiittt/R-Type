/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** client
*/

#include "client/NetworkClient.hpp"
#include <SFML/Graphics.hpp>
#include <iostream>
#include <optional>
#include <string>
#include <vector>
#include "client/Hud.hpp"
#include "client/client.hpp"

// one color per slot (4 players max)
const sf::Color SLOT_COLORS[4] = {
    sf::Color::Red, sf::Color::Cyan, sf::Color::Green, sf::Color::Yellow
};

sf::Color slotColor(uint8_t slot)
{
    if (slot < 4)
        return SLOT_COLORS[slot];
    return sf::Color::White;
}

std::string playerName(uint8_t slot)
{
    return "P" + std::to_string(slot + 1);
}

uint8_t readButtons(bool windowFocused)
{
    uint8_t buttons = 0;

    if (!windowFocused)
        return buttons;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
        buttons |= Button::LEFT;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
        buttons |= Button::RIGHT;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up))
        buttons |= Button::JUMP;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::X))
        buttons |= Button::ATTACK;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::C))
        buttons |= Button::SPECIAL;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::V))
        buttons |= Button::SHIELD;
    return buttons;
}

void drawEntity(sf::RenderWindow &window, const EntityInfo &entity, uint8_t mySlot)
{
    sf::RectangleShape shape({static_cast<float>(entity.width), static_cast<float>(entity.height)});
    shape.setPosition({entity.x, entity.y});

    if (entity.type == EntityType::PLATFORM)
        shape.setFillColor(sf::Color(90, 90, 90));
    else if (entity.type == EntityType::PROJECTILE)
        shape.setFillColor(sf::Color(255, 220, 0));
    else if (entity.type == EntityType::ROCK)
        shape.setFillColor(sf::Color(130, 90, 50));
    else
        shape.setFillColor(slotColor(entity.slot));

    if (entity.type == EntityType::PLAYER && entity.slot == mySlot) {
        shape.setOutlineColor(sf::Color::White);
        shape.setOutlineThickness(2.f);
    }
    window.draw(shape);
}

void drawSnapshot(sf::RenderWindow &window, Hud &hud, const Snapshot &snapshot, uint8_t mySlot)
{
    // platforms first so the players are drawn on top of them
    for (const EntityInfo &entity : snapshot.entities) {
        if (entity.type == EntityType::PLATFORM)
            drawEntity(window, entity, mySlot);
    }
    for (const EntityInfo &entity : snapshot.entities) {
        if (entity.type != EntityType::PLATFORM)
            drawEntity(window, entity, mySlot);
    }

    std::vector<PlayerHudInfo> hudPlayers;
    for (const PlayerInfo &player : snapshot.players) {
        PlayerHudInfo info;
        info.name = playerName(player.slot);
        info.percent = player.damage;
        info.lives = player.lives;
        info.color = slotColor(player.slot);
        hudPlayers.push_back(info);
    }
    hud.draw(window, hudPlayers);
}

void drawPhase(sf::RenderWindow &window, Hud &hud, const Snapshot &snapshot)
{
    if (snapshot.phase != MatchPhase::MATCH_OVER)
        return;
    if (snapshot.winner == smashPacket::NO_SLOT)
        hud.drawMessage(window, "Draw!", "", sf::Color::White);
    else
        hud.drawMessage(window, playerName(snapshot.winner) + " wins!", "", slotColor(snapshot.winner));
}

int main(int ac, char **av)
{
    // usage: ./r-type_client [host] [port]
    std::string host = DEFAULT_HOST;
    unsigned short port = DEFAULT_PORT;
    if (ac >= 2)
        host = av[1];
    if (ac >= 3)
        port = static_cast<unsigned short>(std::stoi(av[2]));

    NetworkClient network;
    if (!network.connect(host, port))
        return 1;

    sf::RenderWindow window(sf::VideoMode({WIDTH, HEIGHT}), "Smash Ultimate");
    window.setFramerateLimit(60);

    sf::Font font;
    if (!font.openFromFile("assets/fonts/DejaVuSans.ttf"))
        return 1;
    Hud hud(font);

    ConnectionState connection = ConnectionState::CONNECTING;
    uint8_t mySlot = smashPacket::NO_SLOT;
    bool ready = false;
    std::optional<Snapshot> snapshot;

    sf::Clock retryClock;
    network.sendConnectRequest();

    while (window.isOpen()) {
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();

            if (const auto *key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::Escape)
                    window.close();
            }
        }

        // read every packet sent by the server since the last frame
       for (Packet &packet : network.receiveAll()) {
            try {
                OpCode opcode = packet.decodeData<OpCode>();

                if (opcode == OpCode::CONNECT_ACCEPT) {
                    mySlot = packet.decodeData<uint8_t>();
                    connection = ConnectionState::CONNECTED;
                } else if (opcode == OpCode::CONNECT_REJECT) {
                    connection = ConnectionState::REJECTED;
                } else if (opcode == OpCode::SNAPSHOT) {
                    snapshot = smashPacket::readSnapshot(packet);
                }
            } catch (const std::exception &) {
                // a broken packet is ignored
            }
        }

        // after a match the player has to be ready again
        if (snapshot && snapshot->phase == MatchPhase::MATCH_OVER)
            ready = false;

        // no lobby screen so the player is ready as soon as he is in the lobby
        bool inLobby = snapshot && snapshot->phase == MatchPhase::WAITING;
        if (connection == ConnectionState::CONNECTED && inLobby && !ready) {
            network.sendReady();
            ready = true;
        }

        // UDP can lose the request send it again until the server answers
        if (connection == ConnectionState::CONNECTING
            && retryClock.getElapsedTime().asSeconds() > CONNECT_RETRY_DELAY) {
            network.sendConnectRequest();
            retryClock.restart();
        }

        // every frame also tells the server that we are still here
        if (connection == ConnectionState::CONNECTED)
            network.sendInput(readButtons(window.hasFocus()));

        window.clear(sf::Color(20, 20, 40));
        if (connection == ConnectionState::CONNECTING) {
            hud.drawMessage(window, "Connecting...", host + ":" + std::to_string(port), sf::Color::White);
        } else if (connection == ConnectionState::REJECTED) {
            hud.drawMessage(window, "Connection refused",
                "Server full or match already started (Escape to quit)", sf::Color::Red);
        } else if (snapshot) {
            drawSnapshot(window, hud, *snapshot, mySlot);
            drawPhase(window, hud, *snapshot);
        } else {
            hud.drawMessage(window, "Connected as " + playerName(mySlot),
                "Waiting for the server...", slotColor(mySlot));
        }
        window.display();
    }

    network.disconnect();
    return 0;
}