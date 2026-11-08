/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** BlastServer
*/

#ifndef BLASTGRID_SERVER_HPP_
#define BLASTGRID_SERVER_HPP_

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <random>
#include <unordered_map>
#include <vector>
#include "blastgrid/Arena.hpp"
#include "blastgrid/Components.hpp"
#include "blastgrid/Player.hpp"
#include "blastgrid/Protocol.hpp"
#include "engine/ecs/registry.hpp"
#include "engine/network/NetworkServer.hpp"
#include "engine/network/Packet.hpp"
#include "engine/network/PacketsQueue.hpp"

namespace blastgrid {

class BlastServer {
    public:
        static constexpr uint8_t MAX_PLAYERS = blastPacket::MAX_PLAYERS;
        static constexpr std::size_t MIN_PLAYERS = 2;
        static constexpr uint8_t WINS_TO_MATCH = 3;

        static constexpr float COUNTDOWN_TIME = 3.F;
        static constexpr float ROUND_OVER_TIME = 3.F;
        static constexpr float MATCH_OVER_TIME = 5.F;

        static constexpr float BOMB_FUSE = DEFAULT_FUSE;
        static constexpr float BLINK_TIME = 0.8F;
        static constexpr float FLAME_TIME = 0.5F;
        static constexpr float POWER_UP_CHANCE = 0.3F;

        static constexpr int START_BOMBS = 1;
        static constexpr int MAX_BOMBS = 6;
        static constexpr int START_RANGE = 2;
        static constexpr int MAX_RANGE = 8;
        static constexpr int START_SPEED = 4;
        static constexpr int MAX_SPEED = 8;

        BlastServer(engine::net::PacketsQueue<engine::net::Packet> &roomQueue, engine::net::NetworkServer &network);

        static void setArenas(const std::vector<arena> &arenas);

        void run();
        void stop();
        blastPacket::Phase getPhase() const;

    private:
        void handlePackets();
        void handlePacket(engine::net::Packet &packet);
        void onConnect(int clientId);
        void removePlayer(int clientId, const char *reason);
        int findFreeSlot() const;

        void send(int clientId, blastPacket::OpCode opcode);
        void send(int clientId, blastPacket::OpCode opcode, uint8_t data);
        void sendToAll(engine::net::Packet packet);
        void sendSnapshot();

        void buildArena(std::size_t index, bool withCrates);
        std::size_t spawnPlayer(uint8_t slot);
        void placeAtSpawn(Player &player);
        void applyInputs();
        bool walkable(cell spot);
        cell currentCell(const Player &player);
        static cell neighbour(cell spot, blastPacket::Direction direction);
        void handlePickups();
        void handleDeaths();

        void placeBomb(Player &player);
        std::optional<std::size_t> bombAt(cell spot);
        std::optional<std::size_t> flameAt(cell spot);
        int activeBombs(uint8_t slot);
        void resolveExplosions();
        void explode(std::size_t bomb);
        void burn(cell spot);
        tile_kind crateLeftover();
        void clearBombsAndFlames();

        void updateMatch(float elapsed);
        bool everyoneReady() const;
        void startRound();
        void endRound();
        void endMatch();
        void backToWaiting();
        void resetPlayer(Player &player);
        std::size_t aliveCount() const;
        bool worldRuns() const;
        uint16_t timeLeft() const;

        static std::vector<arena> s_arenas;

        registry _registry;
        engine::net::PacketsQueue<engine::net::Packet> &_roomQueue;
        engine::net::NetworkServer &_network;
        std::unordered_map<int, Player> _players;
        std::atomic<blastPacket::Phase> _phase{blastPacket::Phase::WAITING};
        std::atomic<bool> _running{true};

        const std::vector<arena> _arenas;
        std::size_t _arenaIndex = 0;
        uint8_t _round = 0;
        uint8_t _winner = blastPacket::NO_SLOT;
        float _phaseTimer = 0.F;
        std::mt19937 _random{std::random_device{}()};
};

}

#endif
