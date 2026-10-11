/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** Packet
*/

#ifndef PACKET_HPP_
#define PACKET_HPP_

#include <vector>
#include <stdint.h>
#include <string>
#include <stdexcept>
#include <iostream>
#include <cstring>

namespace smashPacket {

constexpr size_t PACKET_ERROR = 84;
constexpr size_t PACKET_SUCCESS = 0;

// docs/Opcodes.md
enum class OpCode : uint8_t {
    // 0x00 to 0x0F : Connection & Lobby Management
    CONNECT_REQUEST = 0x01,
    CONNECT_ACCEPT = 0x02,
    DISCONNECT = 0x03,
    PING = 0x04,
    PONG = 0x05,

    // 0x10 to 0x1F : Game Lifecycle
    ROOM_READY = 0x10,
    GAME_START = 0x11,
    GAME_OVER = 0x12,

    // 0x20 to 0x2F : Player Inputs
    PLAYER_MOVE = 0x20,
    PLAYER_SHOOT_PRESSED = 0x21,
    PLAYER_SHOOT_RELEASED = 0x22,

    // 0x30 to 0x4F : World Synchronization
    ENTITY_SPAWN = 0x30,
    ENTITY_DESTROY = 0x31,
    ENTITY_POSITION_UPDATE = 0x32,
    ENTITY_HEALTH_UPDATE = 0x33,
    SCORE_UPDATE = 0x34,
};

struct Packet {
    int clientId;
    std::vector<uint8_t> data;
};

template <typename T>
int encodeAndPushDataToVec(std::vector<uint8_t> &data, const T &value);
void encodeStringToVec(std::vector<uint8_t> &data, const std::string &str);

template <typename T>
T decodeDataFromVec(const std::vector<uint8_t> &data, size_t &offset);
std::string decodeStrFromVec(const std::vector<uint8_t> &data, size_t &offset);
}


#endif /* !PACKET_HPP_ */
