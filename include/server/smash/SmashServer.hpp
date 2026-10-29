/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** SmashServer
*/

#ifndef SMASHSERVER_HPP_
#define SMASHSERVER_HPP_

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include "components/components.hpp"
#include "engine/ecs/registry.hpp"
#include "engine/math/vec2.hpp"
#include "protocol/Protocol.hpp"
#include "server/NetworkServer.hpp"
#include "server/PacketsQueue.hpp"
#include "server/smash/Player.hpp"

class SmashServer {
    public:
        static constexpr uint8_t MAX_PLAYERS = 4;
        static constexpr std::chrono::seconds TIMEOUT{3}; // no packet for that long: the client crashed

        // Arena in px, the client window is 1280x720
        static constexpr vec2 STAGE_POS{240.F, 560.F};
        static constexpr vec2 STAGE_SIZE{800.F, 60.F};
        static constexpr vec2 PLAYER_SIZE{50.F, 80.F};
        static constexpr float SPAWN_Y = 300.F;
        static constexpr float FALL_LIMIT = 1000.F; // below that the player goes back to its spawn point

        // Basic attack: a box in front of the character
        static constexpr vec2 ATTACK_SIZE{40.F, 30.F};
        static constexpr float ATTACK_Y = 20.F;           // from the top of the character
        static constexpr float ATTACK_DURATION = 0.25F;   // s
        static constexpr float ATTACK_DAMAGE = 8.F;       // %
        static constexpr float ATTACK_KNOCKBACK = 400.F;  // px/s at 0%
        static constexpr float ATTACK_KNOCKBACK_SCALE = 8.F; // px/s more per % of the target
        static constexpr vec2 KNOCKBACK_DIR{0.8F, -0.6F}; // up and away, for an attacker facing right
        static constexpr float HITSTUN = 0.3F;            // s without control after being hit

        // Special attack: a projectile shot straight ahead
        static constexpr vec2 PROJECTILE_SIZE{20.F, 12.F};
        static constexpr float PROJECTILE_Y = 30.F;               // from the top of the character
        static constexpr float PROJECTILE_SPEED = 700.F;          // px/s
        static constexpr float PROJECTILE_LIFETIME = 1.F;         // s before it vanishes
        static constexpr float PROJECTILE_DAMAGE = 5.F;           // %
        static constexpr float PROJECTILE_KNOCKBACK = 200.F;      // px/s at 0%
        static constexpr float PROJECTILE_KNOCKBACK_SCALE = 3.F;  // px/s more per % of the target
        static constexpr float SPECIAL_DURATION = 0.35F;          // s in SPECIAL_ATTACK after a shot

        // roomQueue: packets the RoomManager gives to this room
        // networkQueue: shared with NetworkServer, to send packets
        SmashServer(PacketsQueue<smashPacket::Packet> &roomQueue, PacketsQueue<smashPacket::Packet> &networkQueue,
            NetworkServer &network);

        void run();
        void stop();
        smashPacket::MatchPhase getPhase() const; // safe from another thread

    private:
        // Received packets (HandlePackets.cpp)
        void handlePackets();
        void handlePacket(smashPacket::Packet &packet);
        void onConnect(int clientId);

        // Sent packets (SendPackets.cpp)
        void send(int clientId, smashPacket::OpCode opcode);
        void send(int clientId, smashPacket::OpCode opcode, uint8_t data);
        void sendToAll(smashPacket::Packet packet);
        void sendSnapshot();

        // Players (HandlePlayers.cpp)
        int findFreeSlot() const; // -1: no free slot
        uint8_t slotOf(std::size_t entity) const; // NO_SLOT: not a character
        void removePlayer(int clientId, const char *reason);
        void checkTimeouts();

        // World (ECS) (HandleWorld.cpp)
        void spawnStage();
        std::size_t spawnCharacter(uint8_t slot);
        static vec2 spawnPoint(uint8_t slot);
        void applyInputs();
        void respawnFallenPlayers();

        // Basic attack and hits (HandleAttack.cpp)
        void startAttack(Player &player);
        void endAttack(Player &player);
        void updateCombat(float dt);
        void applyHits(Player &attacker);
        void hitPlayer(Player &victim, const component::hit_box &box, bool towardLeft);

        // Special attack (HandleSpecialAttack.cpp)
        void startSpecial(Player &player);
        void updateProjectiles();
        void removeProjectiles(std::size_t ownerEntity);

        registry _registry; // only used by the game thread

        PacketsQueue<smashPacket::Packet> &_roomQueue;
        PacketsQueue<smashPacket::Packet> &_networkQueue;
        NetworkServer &_network;
        std::unordered_map<int, Player> _players; // key: clientId given by NetworkServer
        std::atomic<smashPacket::MatchPhase> _phase{smashPacket::MatchPhase::WAITING}; // read by the RoomManager
        std::atomic<bool> _running{true};
};

#endif /* !SMASHSERVER_HPP_ */
