/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** client
*/

#pragma once

#include <cstdint>
#include "engine/network/Packet.hpp"
#include "protocol/Protocol.hpp"

namespace Button = smashPacket::Button;
using engine::net::Packet;
using smashPacket::EntityInfo;
using smashPacket::EntityState;
using smashPacket::EntityType;
using smashPacket::MatchPhase;
using smashPacket::OpCode;
using smashPacket::PlayerInfo;
using smashPacket::RoomInfo;
using smashPacket::Snapshot;

inline constexpr unsigned int WIDTH = 1280;
inline constexpr unsigned int HEIGHT = 720;
inline constexpr const char *DEFAULT_HOST = "127.0.0.1";
inline constexpr unsigned short DEFAULT_PORT = 4242;

// time between two CONNECT_REQUEST while the server does not answer, in seconds
inline constexpr float CONNECT_RETRY_DELAY = 0.5f;

inline constexpr uint8_t ROOM_MAX_PLAYERS = 4;
inline constexpr uint8_t ROOM_MIN_PLAYERS = 2;

// PS5 controller, numbers of the buttons on Linux
inline constexpr unsigned int CONTROLLER_ID = 0;
inline constexpr float STICK_DEADZONE = 30.f;
// pushed far down, so running with the stick a bit down does not drop the player
inline constexpr float STICK_DOWN_DEADZONE = 60.f;
inline constexpr unsigned int PS_CROSS = 0;
inline constexpr unsigned int PS_CIRCLE = 1;
inline constexpr unsigned int PS_SQUARE = 3;
inline constexpr unsigned int PS_R1 = 5;

enum class ConnectionState {
    CHOOSING,
    CONNECTING,
    CONNECTED,
    REJECTED
};