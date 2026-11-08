/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Protocol
*/

#ifndef PROTOCOL_HPP_
#define PROTOCOL_HPP_

#include <cstdint>
#include <vector>
#include "engine/network/Packet.hpp"

// docs/Protocol.md
// Every packet is an OpCode (1 byte) followed by its data.
namespace smashPacket {

constexpr uint8_t MAX_ENTITIES = 64;
constexpr uint8_t NO_SLOT = 0xFF;
constexpr uint16_t NO_TIMER = 0xFFFF; // Snapshot::timeLeft when no time is counting down
constexpr uint8_t SKIN_COUNT = 4;     // PLAYER_READY: skin from 0 to SKIN_COUNT - 1
constexpr uint8_t NO_ITEM = 0xFF;     // PlayerInfo::heldItem when the player holds nothing

enum class OpCode : uint8_t {
    // 0x00 to 0x0F : Connection
    CONNECT_REQUEST = 0x01,
    CONNECT_ACCEPT = 0x02,
    DISCONNECT = 0x03,
    CONNECT_REJECT = 0x04,
    PLAYER_LEFT = 0x05,

    // 0x10 to 0x1F : Lobby
    PLAYER_READY = 0x10,
    LIST_ROOMS = 0x11,
    ROOM_LIST = 0x12,
    CREATE_ROOM = 0x13,
    JOIN_ROOM = 0x14,
    LEAVE_ROOM = 0x15,

    // 0x20 to 0x2F : Player inputs
    PLAYER_INPUT = 0x20,

    // 0x30 to 0x3F : World synchronization
    SNAPSHOT = 0x30,

    // 0x40 to 0x4F : Game events
    PLAYER_DIED = 0x40,
};

// PLAYER_INPUT: one bit per button held down
namespace Button {
    constexpr uint8_t LEFT = 1 << 0;
    constexpr uint8_t RIGHT = 1 << 1;
    constexpr uint8_t JUMP = 1 << 2;
    constexpr uint8_t ATTACK = 1 << 3;
    constexpr uint8_t SPECIAL = 1 << 4;
    constexpr uint8_t SHIELD = 1 << 5;
    constexpr uint8_t DOWN = 1 << 6;
}

enum class MatchPhase : uint8_t { WAITING, COUNTDOWN, FIGHTING, ROUND_OVER, MATCH_OVER };
enum class EntityType : uint8_t { PLAYER, PLATFORM, PROJECTILE, ROCK, ITEM, BOMB };
enum class EntityState : uint8_t { IDLE, RUN, JUMP, ATTACK, SPECIAL, HIT, SHIELD };

struct PlayerInfo {
    uint8_t slot = 0;
    uint8_t lives = 0;
    uint16_t damage = 0;    // %
    uint8_t wins = 0;       // rounds won
    uint8_t skin = 0;       // character chosen with PLAYER_READY
    uint8_t heldItem = NO_ITEM; // index in config/items.json of the item it holds
};

struct EntityInfo {
    uint32_t id = 0;
    EntityType type = EntityType::PLAYER;
    uint8_t slot = NO_SLOT; // player it is or belongs to. ITEM: index in config/items.json
    EntityState state = EntityState::IDLE;
    uint8_t facingLeft = 0;
    float x = 0.f;
    float y = 0.f;
    uint16_t width = 0;
    uint16_t height = 0;
};

struct Snapshot {
    MatchPhase phase = MatchPhase::WAITING;
    uint8_t round = 0;
    uint8_t winner = NO_SLOT;
    uint16_t timeLeft = NO_TIMER; // s, COUNTDOWN or FIGHTING with a time limit
    std::vector<PlayerInfo> players;
    std::vector<EntityInfo> entities;
};

struct RoomInfo {
    uint8_t id = 0;
    uint8_t players = 0;
    MatchPhase phase = MatchPhase::WAITING;
};

// Data after the SNAPSHOT opcode. readSnapshot throws if the packet is too short.
void writeSnapshot(engine::net::Packet &packet, const Snapshot &snapshot);
Snapshot readSnapshot(engine::net::Packet &packet);

// Data after the ROOM_LIST opcode. readRoomList throws if the packet is too short.
void writeRoomList(engine::net::Packet &packet, const std::vector<RoomInfo> &rooms);
std::vector<RoomInfo> readRoomList(engine::net::Packet &packet);

}

#endif /* !PROTOCOL_HPP_ */
