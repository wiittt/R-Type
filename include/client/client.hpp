/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** client
*/

#pragma once

#include "protocol/Protocol.hpp"

namespace Button = smashPacket::Button;
using smashPacket::EntityInfo;
using smashPacket::EntityType;
using smashPacket::MatchPhase;
using smashPacket::OpCode;
using smashPacket::Packet;
using smashPacket::PlayerInfo;
using smashPacket::Snapshot;

inline constexpr unsigned int WIDTH = 1280;
inline constexpr unsigned int HEIGHT = 720;
inline constexpr const char *DEFAULT_HOST = "127.0.0.1";
inline constexpr unsigned short DEFAULT_PORT = 4242;

// time between two CONNECT_REQUEST while the server does not answer in seconds
inline constexpr float CONNECT_RETRY_DELAY = 0.5f;

enum class ConnectionState {
    CONNECTING,
    CONNECTED,
    REJECTED
};