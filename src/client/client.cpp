/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** client
*/

#include "engine/network/NetworkClient.hpp"
#include <SFML/Graphics.hpp>
#include <cstdint>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
#include "client/Assets.hpp"
#include "client/Audio.hpp"
#include "client/Background.hpp"
#include "client/CharacterSelect.hpp"
#include "client/ClientMessages.hpp"
#include "client/Colors.hpp"
#include "client/Controls.hpp"
#include "client/Hud.hpp"
#include "client/Input.hpp"
#include "client/ScreenShake.hpp"
#include "client/Screens.hpp"
#include "client/SnapshotSounds.hpp"
#include "client/Views.hpp"
#include "client/World.hpp"
#include "client/client.hpp"

// join the first room waiting for players, or create one
static void chooseRoom(engine::net::NetworkClient &network, const std::vector<RoomInfo> &rooms)
{
    for (const RoomInfo &room : rooms) {
        if (room.phase == MatchPhase::WAITING && room.players < ROOM_MAX_PLAYERS) {
            sendJoinRoom(network, room.id);
            return;
        }
    }
    sendCreateRoom(network);
}

// read the port from the command line, false if it is not between 1 and 65535
static bool parsePort(const std::string &text, unsigned short &port)
{
    std::size_t end = 0;
    int value = 0;

    try {
        value = std::stoi(text, &end);
    } catch (const std::exception &) {
        return false;
    }
    // reject "42abc", stoi stops at the letters
    if (end != text.size() || value < 1 || value > 65535)
        return false;
    port = static_cast<unsigned short>(value);
    return true;
}

int main(int ac, char **av)
{
    // ./r-type_client [host] [port]
    std::string host = DEFAULT_HOST;
    unsigned short port = DEFAULT_PORT;
    if (ac >= 2)
        host = av[1];
    if (ac >= 3 && !parsePort(av[2], port)) {
        std::cerr << "Invalid port: " << av[2] << " (1 to 65535)" << std::endl;
        std::cerr << "Usage: " << av[0] << " [host] [port]" << std::endl;
        return 1;
    }

    engine::net::NetworkClient network;
    if (!network.connect(host, port))
        return 1;

    sf::RenderWindow window(sf::VideoMode({WIDTH, HEIGHT}), "Smash Ultimate");
    window.setFramerateLimit(60);

    sf::Font font;
    if (!font.openFromFile("assets/fonts/DejaVuSans.ttf"))
        return 1;
    Hud hud(font);
    Controls controls;
    CharacterSelect selector;

    engine_config config = loadConfig();
    controls.applyBindings(config.input_bindings.keys);

    SkinSprites skins;
    loadSkins(skins, config.assets);

    World world;
    ArenaTextures arenaTextures;
    loadArena(arenaTextures, world, config.assets);

    Background background;
    background.load(config.assets);

    Audio audio;
    audio.load(SOUNDS_FOLDER);
    audio.setVolumes(static_cast<float>(controls.getMusicVolume()),
        static_cast<float>(controls.getEffectsVolume()));
    audio.playMusic();

    // the game starts on the character selection, we connect after
    ConnectionState connection = ConnectionState::CHOOSING;
    uint8_t mySlot = smashPacket::NO_SLOT;
    bool paused = false;
    std::optional<Snapshot> snapshot;

    std::optional<uint16_t> lastSequence;
    uint16_t snapshotSequence = 0;
    unsigned int lostPackets = 0;

    engine::camera camera = FULL_ARENA;
    ScreenShake shake;
    sf::Clock frameClock;

    sf::Clock retryClock;
    sf::Clock readyClock;

    std::optional<uint8_t> leftSlot;
    sf::Clock leftClock;

    while (window.isOpen()) {
        bool canOpenMenu = connection == ConnectionState::CHOOSING || connection == ConnectionState::CONNECTED;

        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();

            if (const auto *key = event->getIf<sf::Event::KeyPressed>()) {
                // the menu is waiting for a new key
                if (paused && controls.isWaitingForKey())
                    controls.handleKey(key->code);
                // Escape closes the menu, or quits if it is closed
                else if (key->code == sf::Keyboard::Key::Escape && paused)
                    paused = false;
                else if (key->code == sf::Keyboard::Key::Escape)
                    window.close();
                else if (key->code == sf::Keyboard::Key::P && canOpenMenu)
                    paused = !paused;
                else if (paused)
                    controls.handleKey(key->code);
                else if (connection == ConnectionState::CHOOSING)
                    selector.handleKey(key->code);
            }
        }

        audio.setVolumes(static_cast<float>(controls.getMusicVolume()),
            static_cast<float>(controls.getEffectsVolume()));

        if (connection == ConnectionState::CHOOSING && selector.isConfirmed()) {
            connection = ConnectionState::CONNECTING;
            sendConnectRequest(network);
            retryClock.restart();
        }

        for (Packet &packet : network.receiveAll()) {
            uint16_t sequence = packet.getSequence();

            // count lost packets, a gap in the numbers means some were lost
            if (!lastSequence || engine::net::isNewerSequence(sequence, *lastSequence)) {
                if (lastSequence)
                    lostPackets += static_cast<uint16_t>(sequence - *lastSequence) - 1;
                lastSequence = sequence;
            }

            try {
                OpCode opcode = packet.decodeData<OpCode>();

                if (opcode == OpCode::ROOM_LIST && connection == ConnectionState::CONNECTING) {
                    chooseRoom(network, smashPacket::readRoomList(packet));
                } else if (opcode == OpCode::CONNECT_ACCEPT) {
                    mySlot = packet.decodeData<uint8_t>();
                    connection = ConnectionState::CONNECTED;
                } else if (opcode == OpCode::CONNECT_REJECT) {
                    connection = ConnectionState::REJECTED;
                } else if (opcode == OpCode::PLAYER_LEFT) {
                    leftSlot = packet.decodeData<uint8_t>();
                    leftClock.restart();
                } else if (opcode == OpCode::SNAPSHOT) {
                    // skip snapshots older than the one on screen
                    if (!snapshot || engine::net::isNewerSequence(sequence, snapshotSequence)) {
                        Snapshot next = smashPacket::readSnapshot(packet);

                        if (snapshot) {
                            playSnapshotSounds(audio, *snapshot, next);
                            shake.onSnapshot(*snapshot, next);
                        }
                        snapshot = next;
                        snapshotSequence = sequence;
                        world.applySnapshot(*snapshot, skins, mySlot, selector.getSelected());
                    }
                }
            } catch (const std::exception &) {
                // ignore broken packets
            }
        }

        // send ready again while waiting, UDP can lose it
        bool inLobby = snapshot && snapshot->phase == MatchPhase::WAITING;
        if (connection == ConnectionState::CONNECTED && inLobby
            && readyClock.getElapsedTime().asSeconds() > CONNECT_RETRY_DELAY) {
            sendReady(network, static_cast<uint8_t>(selector.getSelected()));
            readyClock.restart();
        }

        // send the connect request again until the server answers
        if (connection == ConnectionState::CONNECTING
            && retryClock.getElapsedTime().asSeconds() > CONNECT_RETRY_DELAY) {
            sendConnectRequest(network);
            retryClock.restart();
        }

        // sent every frame so the server knows we are still here, no buttons in pause
        if (connection == ConnectionState::CONNECTED) {
            uint8_t buttons = 0;
            if (!paused)
                buttons = readButtons(controls, window.hasFocus());
            sendInput(network, buttons);
        }

        bool colorblind = controls.isColorblind();

        window.clear(sf::Color(20, 20, 40));

        float frameTime = frameClock.restart().asSeconds();
        if (connection == ConnectionState::CONNECTED && snapshot)
            camera = engine::update_camera(camera, cameraTarget(*snapshot, config.camera),
                config.camera.follow_speed, frameTime);
        shake.update(frameTime);

        // the background never zooms
        window.setView(gameView(window.getSize(), FULL_ARENA));
        background.draw(window);

        if (connection == ConnectionState::CONNECTED && snapshot) {
            window.setView(gameView(window.getSize(), shake.apply(camera)));
            world.draw(window, hud, skins, mySlot, colorblind);
        }

        window.setView(hudView(window.getSize()));
        if (connection == ConnectionState::CHOOSING) {
            selector.draw(window, hud, skins);
            if (paused)
                controls.draw(window, hud, "Settings");
        } else if (connection == ConnectionState::CONNECTING) {
            hud.drawMessage(window, "Connecting...", host + ":" + std::to_string(port), sf::Color::White);
        } else if (connection == ConnectionState::REJECTED) {
            hud.drawMessage(window, "Connection refused",
                "Server full or match already started (Escape to quit)", sf::Color::Red);
        } else if (snapshot) {
            drawPlayersHud(window, hud, *snapshot, arenaTextures.items, colorblind);
            drawPhase(window, hud, *snapshot, colorblind);
            if (leftSlot && leftClock.getElapsedTime().asSeconds() < LEFT_MESSAGE_TIME)
                drawPlayerLeft(window, hud, *leftSlot, colorblind);
            if (paused)
                controls.draw(window, hud, "Paused");
        } else {
            hud.drawMessage(window, "Connected as " + playerName(mySlot),
                "Waiting for the server...", slotColor(mySlot, colorblind));
        }
        window.display();
    }

    std::cout << "Packets lost: " << lostPackets << std::endl;
    sendDisconnect(network);
    network.close();
    return 0;
}