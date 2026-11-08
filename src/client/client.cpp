/*
** EPITECH PROJECT, 2026
** delivery
** File description:
** client
*/

// asio must be included before SFML on Windows
#include "engine/network/NetworkClient.hpp"

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
#include "client/Audio.hpp"
#include "client/CharacterSelect.hpp"
#include "client/ClientMessages.hpp"
#include "client/Controls.hpp"
#include "client/Hud.hpp"
#include "client/SpriteRenderer.hpp"
#include "client/client.hpp"
#include "engine/config/config_loader.hpp"
#include "engine/render/camera.hpp"

// assets: the config shared with the server, read from the root of the repository
constexpr const char *CONFIG_PATH = "config/engine.json";

// down: the stick must be pushed far down, so running with it a bit down does not drop the player
constexpr float STICK_DOWN_DEADZONE = 60.f;

// player left: how long "P2 left the game" stays on screen, in seconds
constexpr float LEFT_MESSAGE_TIME = 3.f;

// shield: blue tint of the skin, and color of the rectangle without sprites
const sf::Color SHIELD_TINT(110, 170, 255);
const sf::Color SHIELD_COLOR(0, 120, 255);

// background: one layer of the scenery and how fast it scrolls to the left, in px/s
// the far layers are slower than the near ones, so the scenery seems to have depth (parallax)
struct LayerInfo {
    const char *asset;
    float speed;
};

// from the back to the front, every name is in the asset table of config/engine.json
inline constexpr std::array<LayerInfo, 5> BACKGROUND_LAYERS = {{
    {"bg_sky", 0.f},
    {"bg_stars", 4.f},
    {"bg_mountains_far", 10.f},
    {"bg_clouds", 18.f},
    {"bg_mountains_near", 28.f},
}};

struct BackgroundLayer {
    sf::Texture texture;
    float speed;
};

// textures of the arena, from the asset table of the config
// a missing layer is skipped, an object without texture is drawn as a rectangle
struct WorldTextures {
    std::vector<BackgroundLayer> background;
    std::optional<sf::Texture> rock;
};

// one color per slot (4 players max)
const sf::Color SLOT_COLORS[4] = {
    sf::Color::Red, sf::Color::Cyan, sf::Color::Green, sf::Color::Yellow
};

// colorblind: the same slots with colors any colorblind player can tell apart (Okabe-Ito palette)
const sf::Color COLORBLIND_COLORS[4] = {
    sf::Color(230, 159, 0),     // orange
    sf::Color(0, 114, 178),     // blue
    sf::Color(204, 121, 167),   // pink
    sf::Color(240, 228, 66)     // yellow
};

sf::Color slotColor(uint8_t slot, bool colorblind)
{
    if (slot >= 4)
        return sf::Color::White;
    if (colorblind)
        return COLORBLIND_COLORS[slot];
    return SLOT_COLORS[slot];
}

// shield: the character turns blue while he is protected
sf::Color spriteTint(const EntityInfo &entity)
{
    if (entity.state == EntityState::SHIELD)
        return SHIELD_TINT;
    // white keeps the real colors of the skin
    return sf::Color::White;
}

std::string playerName(uint8_t slot)
{
    return "P" + std::to_string(slot + 1);
}

// packet numbering: true if the packet number a comes after b
// the numbers are 16 bits and go back to 0 after 65535, so we look at the difference
bool isNewer(uint16_t a, uint16_t b)
{
    return static_cast<int16_t>(static_cast<uint16_t>(a - b)) > 0;
}

// join the first room waiting for players, or create one if there is none
void chooseRoom(engine::net::NetworkClient &network, const std::vector<RoomInfo> &rooms)
{
    for (const RoomInfo &room : rooms) {
        if (room.phase == MatchPhase::WAITING && room.players < ROOM_MAX_PLAYERS) {
            sendJoinRoom(network, room.id);
            return;
        }
    }
    sendCreateRoom(network);
}

// sound: the character of a slot in a snapshot, nullptr if he is not in it
const EntityInfo *findCharacter(const Snapshot &snapshot, uint8_t slot)
{
    for (const EntityInfo &entity : snapshot.entities) {
        if (entity.type == EntityType::PLAYER && entity.slot == slot)
            return &entity;
    }
    return nullptr;
}

// sound: the server sends no event, so we compare the new snapshot with the previous one
void playSnapshotSounds(Audio &audio, const Snapshot &before, const Snapshot &after)
{
    // a character who starts an action
    for (const EntityInfo &entity : after.entities) {
        if (entity.type != EntityType::PLAYER)
            continue;
        const EntityInfo *old = findCharacter(before, entity.slot);
        if (old == nullptr || old->state == entity.state)
            continue;
        if (entity.state == EntityState::JUMP)
            audio.play(SoundEffect::JUMP);
        else if (entity.state == EntityState::ATTACK || entity.state == EntityState::SPECIAL)
            audio.play(SoundEffect::ATTACK);
        else if (entity.state == EntityState::HIT)
            audio.play(SoundEffect::HIT);
    }
    // a player who lost a life
    for (const PlayerInfo &player : after.players) {
        for (const PlayerInfo &old : before.players) {
            if (old.slot == player.slot && player.lives < old.lives)
                audio.play(SoundEffect::KO);
        }
    }
}

// PS5 controller buttons held down, nothing if no controller is plugged
uint8_t readController()
{
    uint8_t buttons = 0;

    if (!sf::Joystick::isConnected(CONTROLLER_ID))
        return buttons;

    // left stick or d-pad, from -100 (left) to 100 (right)
    float stickX = sf::Joystick::getAxisPosition(CONTROLLER_ID, sf::Joystick::Axis::X);
    float padX = sf::Joystick::getAxisPosition(CONTROLLER_ID, sf::Joystick::Axis::PovX);
    if (stickX < -STICK_DEADZONE || padX < -STICK_DEADZONE)
        buttons |= Button::LEFT;
    if (stickX > STICK_DEADZONE || padX > STICK_DEADZONE)
        buttons |= Button::RIGHT;

    // down: left stick, from -100 (up) to 100 (down)
    float stickY = sf::Joystick::getAxisPosition(CONTROLLER_ID, sf::Joystick::Axis::Y);
    if (stickY > STICK_DOWN_DEADZONE)
        buttons |= Button::DOWN;

    if (sf::Joystick::isButtonPressed(CONTROLLER_ID, PS_CROSS))
        buttons |= Button::JUMP;
    if (sf::Joystick::isButtonPressed(CONTROLLER_ID, PS_SQUARE))
        buttons |= Button::ATTACK;
    if (sf::Joystick::isButtonPressed(CONTROLLER_ID, PS_CIRCLE))
        buttons |= Button::SPECIAL;
    if (sf::Joystick::isButtonPressed(CONTROLLER_ID, PS_R1))
        buttons |= Button::SHIELD;
    return buttons;
}

// one bit per button held down, see docs/Protocol.md
uint8_t readButtons(const Controls &controls, bool windowFocused)
{
    // buttons pressed in another window must not move the player
    if (!windowFocused)
        return 0;
    return controls.readKeyboard() | readController();
}

// camera: the whole arena, WIDTH x HEIGHT like on the server
const engine::camera FULL_ARENA{vec2{WIDTH / 2.f, HEIGHT / 2.f}, vec2{static_cast<float>(WIDTH), static_cast<float>(HEIGHT)}};

// camera: the engine frames every character still in the arena, like in Smash
// it zooms in when they are close and zooms out when they are far, the whole arena if nobody is there
engine::camera cameraTarget(const Snapshot &snapshot, const engine::camera_config &config)
{
    std::vector<engine::aabb> players;

    for (const EntityInfo &entity : snapshot.entities) {
        if (entity.type != EntityType::PLAYER)
            continue;
        vec2 topLeft{entity.x, entity.y};
        vec2 size{static_cast<float>(entity.width), static_cast<float>(entity.height)};
        players.push_back(engine::aabb{topLeft, topLeft + size});
    }
    std::optional<engine::camera> target = engine::target_camera(players, config);
    if (!target)
        return FULL_ARENA;
    return *target;
}

// the part of the world the camera shows, in the window
// it keeps its shape, with bars on the sides if the window is not 16:9
sf::View gameView(sf::Vector2u windowSize, const engine::camera &camera)
{
    sf::View view({camera.center.x, camera.center.y}, {camera.size.x, camera.size.y});

    if (windowSize.x == 0 || windowSize.y == 0)
        return view;
    float windowRatio = static_cast<float>(windowSize.x) / windowSize.y;
    float gameRatio = static_cast<float>(WIDTH) / HEIGHT;

    if (windowRatio > gameRatio) {
        // window too wide: bars on the left and the right
        float width = gameRatio / windowRatio;
        view.setViewport(sf::FloatRect({(1.f - width) / 2.f, 0.f}, {width, 1.f}));
    } else {
        // window too tall: bars at the top and the bottom
        float height = windowRatio / gameRatio;
        view.setViewport(sf::FloatRect({0.f, (1.f - height) / 2.f}, {1.f, height}));
    }
    return view;
}

// the HUD uses the whole window, bigger or smaller with it but never stretched
sf::View hudView(sf::Vector2u windowSize)
{
    sf::Vector2f size(windowSize);

    if (size.x == 0 || size.y == 0)
        return sf::View(sf::FloatRect({0.f, 0.f}, {static_cast<float>(WIDTH), static_cast<float>(HEIGHT)}));
    float scale = std::min(size.x / WIDTH, size.y / HEIGHT);
    return sf::View(sf::FloatRect({0.f, 0.f}, size / scale));
}

// small white arrow above our own character
void drawMarker(sf::RenderWindow &window, const EntityInfo &entity)
{
    sf::CircleShape arrow(8.f, 3);

    arrow.setOrigin({8.f, 8.f});
    arrow.setRotation(sf::degrees(180.f));
    arrow.setPosition({entity.x + entity.width / 2.f, entity.y - 14.f});
    arrow.setFillColor(sf::Color::White);
    window.draw(arrow);
}

// colorblind: the name above each character, so the players are not told apart by the color only
void drawPlayerName(sf::RenderWindow &window, Hud &hud, const EntityInfo &entity, bool colorblind)
{
    hud.drawCenteredText(window, playerName(entity.slot), 18, slotColor(entity.slot, colorblind),
        {entity.x + entity.width / 2.f, entity.y - 34.f});
}

// a texture stretched on the rectangle of an entity
void drawTextured(sf::RenderWindow &window, const sf::Texture &texture, const EntityInfo &entity)
{
    sf::Sprite sprite(texture);
    sf::Vector2f size(texture.getSize());

    sprite.setPosition({entity.x, entity.y});
    sprite.setScale({entity.width / size.x, entity.height / size.y});
    window.draw(sprite);
}

void drawEntity(sf::RenderWindow &window, Hud &hud, SkinSprites &skins, const WorldTextures &textures,
    const EntityInfo &entity, uint8_t mySlot, std::size_t mySkin, bool colorblind)
{
    bool isPlayer = entity.type == EntityType::PLAYER;

    // rocks: the falling danger of the stage, with its texture when the config has one
    if (entity.type == EntityType::ROCK && textures.rock) {
        drawTextured(window, *textures.rock, entity);
        return;
    }

    // skins: our character has the chosen skin, the others the first one
    // until the server sends the skin of each player
    std::size_t skin = 0;
    if (entity.slot == mySlot)
        skin = mySkin;

    // players are drawn with their animation when the sprites are there
    if (isPlayer && skins[skin].drawPlayer(window, entity, spriteTint(entity))) {
        if (entity.slot == mySlot)
            drawMarker(window, entity);
        drawPlayerName(window, hud, entity, colorblind);
        return;
    }

    sf::RectangleShape shape({static_cast<float>(entity.width), static_cast<float>(entity.height)});
    shape.setPosition({entity.x, entity.y});

    if (entity.type == EntityType::PLATFORM)
        shape.setFillColor(sf::Color(90, 90, 90));
    else if (entity.type == EntityType::PROJECTILE)
        shape.setFillColor(sf::Color(255, 220, 0));
    else if (entity.type == EntityType::ROCK)
        shape.setFillColor(sf::Color(130, 90, 50));
    else if (entity.state == EntityState::SHIELD)
        shape.setFillColor(SHIELD_COLOR);
    else
        shape.setFillColor(slotColor(entity.slot, colorblind));

    // a white border shows which character is ours
    if (isPlayer && entity.slot == mySlot) {
        shape.setOutlineColor(sf::Color::White);
        shape.setOutlineThickness(2.f);
    }
    window.draw(shape);
    if (isPlayer)
        drawPlayerName(window, hud, entity, colorblind);
}

// background: every layer scrolls with the time, not with the frames, so the speed is the same on every computer
// the textures are repeated: when a layer goes out on the left it comes back on the right
void drawBackground(sf::RenderWindow &window, const WorldTextures &textures, float seconds)
{
    for (const BackgroundLayer &layer : textures.background) {
        sf::Vector2u size = layer.texture.getSize();
        sf::Sprite sprite(layer.texture);
        int offset = static_cast<int>(std::fmod(seconds * layer.speed, static_cast<float>(size.x)));

        sprite.setTextureRect(sf::IntRect({offset, 0}, {static_cast<int>(size.x), static_cast<int>(size.y)}));
        sprite.setScale({static_cast<float>(WIDTH) / size.x, static_cast<float>(HEIGHT) / size.y});
        window.draw(sprite);
    }
}

// the game itself: platforms, players, projectiles, rocks
void drawEntities(sf::RenderWindow &window, Hud &hud, SkinSprites &skins, const WorldTextures &textures,
    const Snapshot &snapshot, uint8_t mySlot, std::size_t mySkin, bool colorblind)
{
    // platforms first so the players are drawn on top of them
    for (const EntityInfo &entity : snapshot.entities) {
        if (entity.type == EntityType::PLATFORM)
            drawEntity(window, hud, skins, textures, entity, mySlot, mySkin, colorblind);
    }
    for (const EntityInfo &entity : snapshot.entities) {
        if (entity.type != EntityType::PLATFORM)
            drawEntity(window, hud, skins, textures, entity, mySlot, mySkin, colorblind);
    }
}

// one card per player with his percent and his lives
void drawPlayersHud(sf::RenderWindow &window, Hud &hud, const Snapshot &snapshot, bool colorblind)
{
    std::vector<PlayerHudInfo> hudPlayers;

    for (const PlayerInfo &player : snapshot.players) {
        PlayerHudInfo info;
        info.name = playerName(player.slot);
        info.percent = player.damage;
        info.lives = player.lives;
        info.color = slotColor(player.slot, colorblind);
        hudPlayers.push_back(info);
    }
    hud.draw(window, hudPlayers);
}

// waiting screen: how many players are in the room, the match starts when there are enough
void drawWaiting(sf::RenderWindow &window, Hud &hud, const Snapshot &snapshot)
{
    // size of the HUD view, not of the window in pixels
    sf::Vector2f size = window.getView().getSize();
    std::size_t count = snapshot.players.size();
    std::string title = "Waiting for players... (" + std::to_string(count) + "/"
        + std::to_string(ROOM_MIN_PLAYERS) + ")";

    // enough players: the server starts the countdown once they are all ready
    if (count >= static_cast<std::size_t>(ROOM_MIN_PLAYERS))
        title = "Get ready!";
    // no dark layer: the players still see the arena and their character
    hud.drawCenteredText(window, title, 48, sf::Color::White, {size.x / 2.f, size.y / 2.f - 40.f});
    hud.drawCenteredText(window, "P: settings   Escape: quit", 24, sf::Color(180, 180, 180),
        {size.x / 2.f, size.y / 2.f + 20.f});
}

// 3, 2, 1 before the fight, the timer if the match has a time limit
// game over: the end screen while the server shows the results (MATCH_OVER), then a new match starts
void drawPhase(sf::RenderWindow &window, Hud &hud, const Snapshot &snapshot, bool colorblind)
{
    bool hasTimer = snapshot.timeLeft != smashPacket::NO_TIMER;
    std::string subtitle = "Next match in a few seconds (Escape to quit)";

    if (snapshot.phase == MatchPhase::WAITING)
        drawWaiting(window, hud, snapshot);
    if (snapshot.phase == MatchPhase::COUNTDOWN && hasTimer)
        hud.drawCountdown(window, snapshot.timeLeft);
    if (snapshot.phase == MatchPhase::FIGHTING && hasTimer)
        hud.drawTimer(window, snapshot.timeLeft);
    if (snapshot.phase != MatchPhase::MATCH_OVER)
        return;
    if (snapshot.winner == smashPacket::NO_SLOT)
        hud.drawMessage(window, "Draw!", subtitle, sf::Color::White);
    else
        hud.drawMessage(window, playerName(snapshot.winner) + " wins!", subtitle,
            slotColor(snapshot.winner, colorblind));
}

// player left: a line at the bottom of the screen, in the color of the player who left
void drawPlayerLeft(sf::RenderWindow &window, Hud &hud, uint8_t slot, bool colorblind)
{
    // size of the HUD view, not of the window in pixels
    sf::Vector2f size = window.getView().getSize();

    hud.drawCenteredText(window, playerName(slot) + " left the game", 28, slotColor(slot, colorblind),
        {size.x / 2.f, size.y - 100.f});
}

// assets: the config of the game, the default one if the file is missing or broken
engine_config loadConfig()
{
    try {
        return config_loader::load_config(CONFIG_PATH);
    } catch (const std::exception &error) {
        std::cerr << error.what() << ", default config used" << std::endl;
    }
    return engine_config{};
}

// assets: the folder of each skin comes from the asset table of the config
// a skin missing from the table or from the disk is drawn as a rectangle
void loadSkins(SkinSprites &skins, const engine::asset_table &assets)
{
    for (std::size_t i = 0; i < SKIN_COUNT; i++) {
        const engine::asset_entry *entry = assets.find(assets.id_of(SKINS[i].asset));

        if (entry == nullptr) {
            std::cerr << "No asset " << SKINS[i].asset << " in " << CONFIG_PATH << ", rectangles are used" << std::endl;
            continue;
        }
        if (!skins[i].load(entry->path))
            std::cerr << "No sprites found in " << entry->path << ", rectangles are used" << std::endl;
    }
}

// one texture of the asset table, nothing if its name or its file is missing
std::optional<sf::Texture> loadTexture(const engine::asset_table &assets, const std::string &name)
{
    const engine::asset_entry *entry = assets.find(assets.id_of(name));
    sf::Texture texture;

    if (entry == nullptr) {
        std::cerr << "No asset " << name << " in " << CONFIG_PATH << ", a rectangle is used" << std::endl;
        return std::nullopt;
    }
    // a missing file is checked first, so SFML prints no error
    if (!std::filesystem::exists(entry->path) || !texture.loadFromFile(entry->path)) {
        std::cerr << "Cannot load " << entry->path << ", a rectangle is used" << std::endl;
        return std::nullopt;
    }
    return texture;
}

// background: the layers found in the asset table, repeated so they can scroll forever
void loadBackground(WorldTextures &textures, const engine::asset_table &assets)
{
    for (const LayerInfo &info : BACKGROUND_LAYERS) {
        std::optional<sf::Texture> texture = loadTexture(assets, info.asset);

        if (!texture)
            continue;
        texture->setRepeated(true);
        textures.background.push_back({std::move(*texture), info.speed});
    }
}

// port given on the command line: false if it is not a number between 1 and 65535
bool parsePort(const std::string &text, unsigned short &port)
{
    std::size_t end = 0;
    int value = 0;

    // std::stoi throws if the text is not a number or is too big for an int
    try {
        value = std::stoi(text, &end);
    } catch (const std::exception &) {
        return false;
    }
    // "42abc": stoi stops at the letters, the whole text must be read
    if (end != text.size() || value < 1 || value > 65535)
        return false;
    port = static_cast<unsigned short>(value);
    return true;
}

int main(int ac, char **av)
{
    // usage: ./r-type_client [host] [port]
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

    // assets: the textures listed in the config, the same table as the server
    engine_config config = loadConfig();

    // config: the keys of config/engine.json replace the default ones, the menu can still change them
    controls.applyBindings(config.input_bindings.keys);

    // skins: the animations of every character, a rectangle for the ones that are missing
    SkinSprites skins;
    loadSkins(skins, config.assets);

    // rocks: the textures of the arena objects, rectangles for the ones that are missing
    WorldTextures worldTextures;
    worldTextures.rock = loadTexture(config.assets, "rock");

    // background: the animated scenery, behind every screen
    loadBackground(worldTextures, config.assets);
    sf::Clock backgroundClock;

    // sound: the missing files are just not played
    Audio audio;
    audio.load(SOUNDS_FOLDER);
    audio.setVolumes(static_cast<float>(controls.getMusicVolume()),
        static_cast<float>(controls.getEffectsVolume()));
    audio.playMusic();

    // the game starts on the character selection, the connection comes after
    ConnectionState connection = ConnectionState::CHOOSING;
    uint8_t mySlot = smashPacket::NO_SLOT;
    // settings: true while the key menu is open (pause in game, settings at launch)
    bool paused = false;
    std::optional<Snapshot> snapshot;

    // packet numbering: the last packet received, the snapshot on screen and the packets lost
    std::optional<uint16_t> lastSequence;
    uint16_t snapshotSequence = 0;
    unsigned int lostPackets = 0;

    // camera: where it looks now, it moves toward its target a bit every frame
    engine::camera camera = FULL_ARENA;
    sf::Clock frameClock;

    sf::Clock retryClock;
    sf::Clock readyClock;

    // player left: the slot of the last player who left, and since when
    std::optional<uint8_t> leftSlot;
    sf::Clock leftClock;

    while (window.isOpen()) {
        // settings: the menu can be opened on the selection screen and in game
        bool canOpenMenu = connection == ConnectionState::CHOOSING || connection == ConnectionState::CONNECTED;

        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();

            if (const auto *key = event->getIf<sf::Event::KeyPressed>()) {
                // the menu waits for a new key: every key goes to it
                if (paused && controls.isWaitingForKey())
                    controls.handleKey(key->code);
                // Escape closes the menu if it is open, else it quits the game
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

        // sound: the volumes of the settings, heard right away
        audio.setVolumes(static_cast<float>(controls.getMusicVolume()),
            static_cast<float>(controls.getEffectsVolume()));

        // the character is chosen: now we connect to the server
        if (connection == ConnectionState::CHOOSING && selector.isConfirmed()) {
            connection = ConnectionState::CONNECTING;
            sendConnectRequest(network);
            retryClock.restart();
        }

        // read every packet sent by the server since the last frame
        for (Packet &packet : network.receiveAll()) {
            uint16_t sequence = packet.getSequence();

            // packet numbering: a jump in the numbers means some packets were lost on the way
            if (!lastSequence || isNewer(sequence, *lastSequence)) {
                if (lastSequence)
                    lostPackets += static_cast<uint16_t>(sequence - *lastSequence) - 1;
                lastSequence = sequence;
            }

            try {
                OpCode opcode = packet.decodeData<OpCode>();

                if (opcode == OpCode::ROOM_LIST && connection == ConnectionState::CONNECTING) {
                    // the server answers CONNECT_REQUEST with its rooms: we pick one
                    chooseRoom(network, smashPacket::readRoomList(packet));
                } else if (opcode == OpCode::CONNECT_ACCEPT) {
                    mySlot = packet.decodeData<uint8_t>();
                    connection = ConnectionState::CONNECTED;
                } else if (opcode == OpCode::CONNECT_REJECT) {
                    connection = ConnectionState::REJECTED;
                } else if (opcode == OpCode::PLAYER_LEFT) {
                    // player left: the server sends the slot of the player who quit or crashed
                    leftSlot = packet.decodeData<uint8_t>();
                    leftClock.restart();
                } else if (opcode == OpCode::SNAPSHOT) {
                    // packet numbering: a late or duplicated snapshot is older than the one on screen
                    if (!snapshot || isNewer(sequence, snapshotSequence)) {
                        Snapshot next = smashPacket::readSnapshot(packet);

                        // sound: what changed since the previous snapshot
                        if (snapshot)
                            playSnapshotSounds(audio, *snapshot, next);
                        snapshot = next;
                        snapshotSequence = sequence;
                    }
                }
            } catch (const std::exception &) {
                // a broken packet is ignored
            }
        }

        // no lobby screen: the player is ready as soon as he is in the lobby
        // UDP can lose it: sent again until the match starts, also after a match
        bool inLobby = snapshot && snapshot->phase == MatchPhase::WAITING;
        if (connection == ConnectionState::CONNECTED && inLobby
            && readyClock.getElapsedTime().asSeconds() > CONNECT_RETRY_DELAY) {
            sendReady(network);
            readyClock.restart();
        }

        // UDP can lose the request: send it again until the server answers
        if (connection == ConnectionState::CONNECTING
            && retryClock.getElapsedTime().asSeconds() > CONNECT_RETRY_DELAY) {
            sendConnectRequest(network);
            retryClock.restart();
        }

        // every frame, also tells the server that we are still here
        // in pause no button is sent so the player stays still
        // (the server ignores them during the countdown and the end screen)
        if (connection == ConnectionState::CONNECTED) {
            uint8_t buttons = 0;
            if (!paused)
                buttons = readButtons(controls, window.hasFocus());
            sendInput(network, buttons);
        }

        // colorblind: the option chosen in the settings, for every color of this frame
        bool colorblind = controls.isColorblind();

        window.clear(sf::Color(20, 20, 40));

        // camera: follows the characters smoothly, with the time and not the frames
        float frameTime = frameClock.restart().asSeconds();
        if (connection == ConnectionState::CONNECTED && snapshot)
            camera = engine::update_camera(camera, cameraTarget(*snapshot, config.camera),
                config.camera.follow_speed, frameTime);

        // the animated background does not zoom: it always fills the game view
        window.setView(gameView(window.getSize(), FULL_ARENA));
        drawBackground(window, worldTextures, backgroundClock.getElapsedTime().asSeconds());

        // the game, seen through the camera
        if (connection == ConnectionState::CONNECTED && snapshot) {
            window.setView(gameView(window.getSize(), camera));
            drawEntities(window, hud, skins, worldTextures, *snapshot, mySlot, selector.getSelected(), colorblind);
        }

        // then the HUD over it, with the view of the whole window
        window.setView(hudView(window.getSize()));
        if (connection == ConnectionState::CHOOSING) {
            selector.draw(window, hud, skins);
            // settings: the key menu over the selection screen
            if (paused)
                controls.draw(window, hud, "Settings");
        } else if (connection == ConnectionState::CONNECTING) {
            hud.drawMessage(window, "Connecting...", host + ":" + std::to_string(port), sf::Color::White);
        } else if (connection == ConnectionState::REJECTED) {
            hud.drawMessage(window, "Connection refused",
                "Server full or match already started (Escape to quit)", sf::Color::Red);
        } else if (snapshot) {
            drawPlayersHud(window, hud, *snapshot, colorblind);
            drawPhase(window, hud, *snapshot, colorblind);
            // player left: the message disappears after a few seconds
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

    // packet numbering: how many packets the network lost during the game
    std::cout << "Packets lost: " << lostPackets << std::endl;
    sendDisconnect(network);
    network.close();
    return 0;
}