/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** BlastClient
*/

#ifndef BLASTGRID_CLIENT_HPP_
#define BLASTGRID_CLIENT_HPP_

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <cstddef>
#include <cstdint>
#include <list>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "blastgrid/Protocol.hpp"
#include "engine/config/config_loader.hpp"
#include "engine/ecs/registry.hpp"
#include "engine/metrics/metrics.hpp"
#include "engine/network/NetworkClient.hpp"
#include "engine/network/Packet.hpp"
#include "engine/render/camera.hpp"
#include "engine/render/draw_list.hpp"
#include "engine/render/render_components.hpp"

namespace blastgrid {

class BlastClient {
    public:
        static constexpr unsigned int WINDOW_WIDTH = 1280;
        static constexpr unsigned int WINDOW_HEIGHT = 720;
        static constexpr unsigned int FRAMERATE = 60;
        static constexpr float RETRY_DELAY = 0.5F;
        static constexpr float CONNECTION_LOST_DELAY = 3.F;
        static constexpr float SNAPSHOT_PERIOD = 1.F / 60.F;
        static constexpr float FRAME_DURATION = 0.08F;
        static constexpr float BLINK_PERIOD = 0.1F;
        static constexpr float MUSIC_VOLUME = 40.F;

        BlastClient(std::string host, unsigned short port, const engine_config &config);

        void run();

    private:
        enum class Connection { CONNECTING, JOINING, IN_ROOM };

        struct Mirror {
            std::size_t entity = 0;
            blastPacket::EntityType type = blastPacket::EntityType::PLAYER;
        };

        struct TextureInfo {
            sf::Texture texture;
            int frames = 1;
            int frameSize = 0;
            float bodyCenterX = 0.F;
            float bodyTop = 0.F;
            float bodyBottom = 0.F;
        };

        void loadTextures();
        void loadKeys();
        void loadSounds();

        void handleEvents();
        uint8_t readButtons() const;

        void updateConnection(float dt);
        void sendMessage(blastPacket::OpCode opcode);
        void sendMessage(blastPacket::OpCode opcode, uint8_t data);
        void handlePackets();
        void handleRoomList(engine::net::Packet &packet);
        void enterRoom(uint8_t slot);
        void backToLobby(const std::string &status);
        void applySnapshot(blastPacket::Snapshot snapshot);
        void mirror(const blastPacket::EntityInfo &info);
        void mirrorTiles(const blastPacket::Snapshot &snapshot);
        component::sprite spriteOf(const blastPacket::EntityInfo &info) const;
        void clearWorld();

        void playEvents(const blastPacket::Snapshot &previous, const blastPacket::Snapshot &next);
        void playSound(const std::string &event);

        void draw(float dt);
        void updateCamera(float dt);
        void drawItem(const draw_item &item);
        void drawMarker();
        void drawHud();
        void drawText(const std::string &text, unsigned int size, sf::Vector2f position, sf::Color color,
            bool centered);
        std::string phaseMessage() const;
        sf::View letterboxed(sf::Vector2f center, sf::Vector2f size) const;
        static sf::Color slotColor(uint8_t slot);

        std::string _host;
        unsigned short _port;
        engine_config _config;
        sf::RenderWindow _window;
        sf::Font _font;
        bool _hasFont = false;
        std::map<std::uint32_t, TextureInfo> _textures;
        std::map<std::string, sf::Keyboard::Key> _keys;
        std::map<std::string, sf::SoundBuffer> _soundBuffers;
        std::list<sf::Sound> _sounds;
        sf::Music _music;
        bool _hasMusic = false;

        engine::net::NetworkClient _network;
        Connection _connection = Connection::CONNECTING;
        std::string _status;
        float _retryTimer = 0.F;
        float _silence = 0.F;
        std::optional<uint8_t> _roomToJoin;
        uint8_t _slot = blastPacket::NO_SLOT;
        bool _ready = false;
        std::optional<uint16_t> _lastSnapshotSequence;
        std::optional<blastPacket::Snapshot> _snapshot;

        registry _world;
        std::unordered_map<std::uint32_t, Mirror> _mirrors;
        std::vector<std::size_t> _tileEntities;
        std::vector<std::size_t> _itemEntities;
        uint8_t _gridWidth = 0;
        uint8_t _gridHeight = 0;
        sf::Clock _sinceSnapshot;
        sf::Clock _animationClock;
        engine::camera _camera;
        bool _hasCamera = false;
        engine::metrics _metrics;
};

}

#endif
