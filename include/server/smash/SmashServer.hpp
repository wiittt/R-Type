/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** SmashServer
*/

#ifndef SMASHSERVER_HPP_
#define SMASHSERVER_HPP_

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <random>
#include <unordered_map>
#include "components/components.hpp"
#include "engine/ecs/registry.hpp"
#include "engine/math/vec2.hpp"
#include "engine/network/NetworkServer.hpp"
#include "game/arenas.hpp"
#include "game/item_systems.hpp"
#include "game/items_config.hpp"
#include "game/rules.hpp"
#include "protocol/Protocol.hpp"
#include "server/smash/Player.hpp"

class SmashServer {
    public:
        static constexpr uint8_t MAX_PLAYERS = 4;
        // No timeout here: the RoomManager forgets a silent client and sends this room a DISCONNECT

        // Arena in px, the client window is 1280x720. The stage and the platforms come from the
        // arena chosen in the rules (game/arenas.hpp), the rest is the same for every arena.
        static constexpr vec2 PLAYER_SIZE{50.F, 80.F};
        static constexpr float SPAWN_Y = 300.F;
        static constexpr vec2 ARENA_MIN{-300.F, -600.F};
        static constexpr vec2 ARENA_MAX{1580.F, 1040.F};

        // Match: WAITING -> COUNTDOWN -> FIGHTING -> MATCH_OVER -> WAITING
        static constexpr std::size_t MIN_PLAYERS = 2; // all of them ready to start a match
        static constexpr float COUNTDOWN_TIME = 3.F;  // s without control before the fight
        static constexpr float RESULTS_TIME = 5.F;    // s on the winner before going back to WAITING

        // Basic attack: a box in front of the character
        static constexpr vec2 ATTACK_SIZE{40.F, 30.F};
        static constexpr float ATTACK_Y = 20.F;           // from the top of the character
        static constexpr float ATTACK_DURATION = 0.25F;   // s
        static constexpr float ATTACK_DAMAGE = 8.F;       // %
        static constexpr float ATTACK_KNOCKBACK = 400.F;  // px/s at 0%
        static constexpr float ATTACK_KNOCKBACK_SCALE = 8.F; // px/s more per % of the target
        static constexpr vec2 KNOCKBACK_DIR{0.8F, -0.6F}; // up and away, for an attacker facing right
        static constexpr float HITSTUN = 0.3F;            // s without control after being hit

        // Hitstop: the whole room freezes for a moment (registry::freeze) so a hit is felt
        static constexpr float HITSTOP_BASE = 0.03F;      // s for any hit
        static constexpr float HITSTOP_PER_DAMAGE = 0.004F; // s more per % of the hit (8 % gives about 0.06 s)
        static constexpr float HITSTOP_MAX = 0.12F;       // s, for the strongest hits (bombs)
        static constexpr float KO_HITSTOP = 0.15F;        // s on a KO during the fight
        static constexpr float LAST_KO_HITSTOP = 0.3F;    // s when the player has no life left

        static constexpr float CHARGE_TIME = 0.5F;
        static constexpr float CHARGE_MAX = 1.5F;
        static constexpr float CHARGED_DAMAGE_SCALE = 2.F;
        static constexpr float CHARGED_ATTACK_DURATION = 0.4F;

        // Special attack: a projectile shot straight ahead
        static constexpr vec2 PROJECTILE_SIZE{20.F, 12.F};
        static constexpr float PROJECTILE_Y = 30.F;               // from the top of the character
        static constexpr float PROJECTILE_SPEED = 700.F;          // px/s
        static constexpr float PROJECTILE_LIFETIME = 1.F;         // s before it vanishes
        static constexpr float PROJECTILE_DAMAGE = 5.F;           // %
        static constexpr float PROJECTILE_KNOCKBACK = 200.F;      // px/s at 0%
        static constexpr float PROJECTILE_KNOCKBACK_SCALE = 3.F;  // px/s more per % of the target
        static constexpr float SPECIAL_DURATION = 0.35F;          // s in SPECIAL_ATTACK after a shot

        static constexpr vec2 ROCK_SIZE{50.F, 50.F};
        static constexpr float ROCK_INTERVAL = 4.F;
        static constexpr float ROCK_GRAVITY_SCALE = 0.4F;
        static constexpr float ROCK_LIFETIME = 5.F;
        static constexpr float ROCK_DAMAGE = 10.F;
        static constexpr float ROCK_KNOCKBACK = 300.F;
        static constexpr float ROCK_KNOCKBACK_SCALE = 5.F;

        // Items (config/items.json): they appear above the stage and fall on it
        static constexpr float ITEM_SPAWN_Y = -100.F;

        // roomQueue: packets the RoomManager gives to this room. Answers go out through network.
        SmashServer(engine::net::PacketsQueue<engine::net::Packet> &roomQueue, engine::net::NetworkServer &network);

        // Rules of the rooms created from now on: main sets them once, before the first room
        static void setRules(const game_rules &rules);
        // Items of the rooms created from now on: same, an empty list means no items
        static void setItems(const items_config &items);

        void run();
        void stop();
        smashPacket::MatchPhase getPhase() const; // safe from another thread

    private:
        // Received packets (HandlePackets.cpp)
        void handlePackets();
        void handlePacket(engine::net::Packet &packet);
        void onConnect(int clientId);

        // Sent packets (SendPackets.cpp)
        void send(int clientId, smashPacket::OpCode opcode);
        void send(int clientId, smashPacket::OpCode opcode, uint8_t data);
        void sendToAll(engine::net::Packet packet);
        void sendSnapshot();

        // Players (HandlePlayers.cpp)
        int findFreeSlot() const; // -1: no free slot
        uint8_t slotOf(std::size_t entity) const; // NO_SLOT: not a character
        void removePlayer(int clientId, const char *reason);

        // World (ECS) (HandleWorld.cpp)
        void spawnStage();
        std::size_t spawnCharacter(uint8_t slot);
        vec2 spawnPoint(uint8_t slot) const;
        void applyInputs();
        void rememberLives();
        void applyKnockOuts();
        void placeAtSpawn(Player &player);
        void removeFromArena(Player &player);

        // Basic attack and hits (HandleAttack.cpp)
        void startAttack(Player &player, bool charged);
        void releaseCharge(Player &player);
        void endAttack(Player &player);
        void updateCombat(float dt);
        void applyHits(Player &attacker);
        // hitstop false: the room does not freeze (projectiles)
        void hitPlayer(Player &victim, const component::hit_box &box, bool towardLeft, uint8_t attackerSlot,
            bool hitstop = true);

        // Shield (HandleShield.cpp)
        void updateShield(Player &player, bool shieldHeld);
        bool isShielding(const Player &player) const;

        // Special attack (HandleSpecialAttack.cpp)
        void startSpecial(Player &player);
        void updateProjectiles();
        void removeProjectiles(std::size_t ownerEntity);

        // Items: spawn, explosions, lost on a KO (HandleItems.cpp)
        void updateItems(float dt);
        void loseItems(Player &player);

        void updateRocks(float dt);
        void spawnRock();
        void removeRocks();

        // Match rules: phases, lives or timer, winner (HandleMatch.cpp)
        void updateMatch(float elapsed);
        bool everyoneReady() const;
        void startCountdown();
        void startFight();
        bool isMatchOver() const;
        void endMatch();
        void backToWaiting();
        void resetPlayers();
        void onKnockOut(Player &player);
        bool isEliminated(const Player &player) const;
        uint8_t findWinner() const; // NO_SLOT: draw
        int startLives() const;
        bool canPlay(const Player &player) const;
        uint16_t timeLeft() const;

        static game_rules s_rules; // NOLINT(cppcoreguidelines-avoid-non-const-global-variables): written by main only
        static items_config s_items; // NOLINT(cppcoreguidelines-avoid-non-const-global-variables): written by main only

        registry _registry; // only used by the game thread

        // in: packets given by the RoomManager. out: clients this room refused, for the RoomManager
        engine::net::PacketsQueue<engine::net::Packet> &_roomQueue;
        engine::net::NetworkServer &_network; // out: every answer goes through it
        std::unordered_map<int, Player> _players; // key: clientId given by NetworkServer
        std::atomic<smashPacket::MatchPhase> _phase{smashPacket::MatchPhase::WAITING}; // read by the RoomManager
        std::atomic<bool> _running{true};

        const game_rules _rules; // copied from s_rules: a room keeps its rules until it closes
        const arena_layout &_arena; // stage and platforms of _rules.arena, before _items that uses it
        float _phaseTimer = 0.F; // s left in COUNTDOWN, FIGHTING (timer mode) or MATCH_OVER
        uint8_t _round = 0;
        uint8_t _winner = smashPacket::NO_SLOT;
        float _rockTimer = 0.F;
        item_spawner _items; // spawns the items of a fight, keeps their definitions for the throws
        std::mt19937 _random{std::random_device{}()};
};

#endif /* !SMASHSERVER_HPP_ */
