/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Protocol
*/

#ifndef BLASTGRID_PROTOCOL_HPP_
#define BLASTGRID_PROTOCOL_HPP_

#include <cstdint>
#include <vector>
#include "engine/network/Packet.hpp"

namespace blastPacket {

constexpr uint8_t MAX_PLAYERS = 4;
constexpr uint8_t MAX_ENTITIES = 32;
constexpr uint8_t MAX_GRID_WIDTH = 31;
constexpr uint8_t MAX_GRID_HEIGHT = 17;
constexpr uint8_t NO_SLOT = 0xFF;
constexpr uint16_t NO_TIMER = 0xFFFF;
constexpr float TILE_SIZE = 48.F;
constexpr uint8_t TILE_MASK = 0x0F;
constexpr uint8_t FLAME_FLAG = 0x80;

enum class OpCode : uint8_t {
    CONNECT_REQUEST = 0x01,
    CONNECT_ACCEPT = 0x02,
    DISCONNECT = 0x03,
    CONNECT_REJECT = 0x04,
    PLAYER_LEFT = 0x05,

    PLAYER_READY = 0x10,
    LIST_ROOMS = 0x11,
    ROOM_LIST = 0x12,
    CREATE_ROOM = 0x13,
    JOIN_ROOM = 0x14,
    LEAVE_ROOM = 0x15,

    PLAYER_INPUT = 0x20,

    SNAPSHOT = 0x30,
};

namespace Button {
    constexpr uint8_t LEFT = 1 << 0;
    constexpr uint8_t RIGHT = 1 << 1;
    constexpr uint8_t UP = 1 << 2;
    constexpr uint8_t DOWN = 1 << 3;
    constexpr uint8_t BOMB = 1 << 4;
}

enum class Phase : uint8_t { WAITING, COUNTDOWN, PLAYING, ROUND_OVER, MATCH_OVER };
enum class Tile : uint8_t { FLOOR, WALL, CRATE, BOMB_UP, FIRE_UP, SPEED_UP };
enum class EntityType : uint8_t { PLAYER, BOMB };
enum class EntityState : uint8_t { IDLE, WALK, BLINK };
enum class Direction : uint8_t { DOWN, UP, LEFT, RIGHT };

struct PlayerInfo {
    uint8_t slot = 0;
    uint8_t alive = 0;
    uint8_t wins = 0;
    uint8_t bombs = 0;
    uint8_t range = 0;
    uint8_t speed = 0;
};

struct EntityInfo {
    uint32_t id = 0;
    EntityType type = EntityType::PLAYER;
    uint8_t slot = NO_SLOT;
    EntityState state = EntityState::IDLE;
    Direction facing = Direction::DOWN;
    float x = 0.F;
    float y = 0.F;
};

struct Snapshot {
    Phase phase = Phase::WAITING;
    uint8_t round = 0;
    uint8_t winner = NO_SLOT;
    uint16_t timeLeft = NO_TIMER;
    uint8_t width = 0;
    uint8_t height = 0;
    std::vector<PlayerInfo> players;
    std::vector<uint8_t> tiles;
    std::vector<EntityInfo> entities;
};

struct RoomInfo {
    uint8_t id = 0;
    uint8_t players = 0;
    Phase phase = Phase::WAITING;
};

void writeSnapshot(engine::net::Packet &packet, const Snapshot &snapshot);
Snapshot readSnapshot(engine::net::Packet &packet);

void writeRoomList(engine::net::Packet &packet, const std::vector<RoomInfo> &rooms);
std::vector<RoomInfo> readRoomList(engine::net::Packet &packet);

}

#endif
