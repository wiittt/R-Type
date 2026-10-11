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
int encodeAndPushDataToVec(std::vector<uint8_t> &data, const T &value)
{
    static_assert(std::is_trivially_copyable_v<T>, "Data Packet Error: T must be trivially copyable"); // Vérifie que le type T peut être copié, effectué lors de la compil
    const uint8_t *rawBytes = reinterpret_cast<const uint8_t *>(&value);
    
    data.insert(data.end(), rawBytes, rawBytes + sizeof(T));
    return PACKET_SUCCESS;
}

void encodeStringToVec(std::vector<uint8_t> &data, const std::string &str) {
    uint32_t size = static_cast<uint32_t>(str.size());

    encodeAndPushDataToVec<uint32_t>(data, size); // Stockage de la taille de la str, pour le offset lors du parsing à la reception

    const uint8_t *strBytes = reinterpret_cast<const uint8_t *>(str.data()); // On se cale sur l'endroit où est stocké la valeur, et on copie sa data en brut (pas l'adresse mémoire)
    data.insert(data.end(), strBytes, strBytes + size); // strBytes est l'itérateur du début, puis on lit jusqu'à it + size
}


template <typename T>
T decodeDataFromVec(const std::vector<uint8_t> &data, size_t &offset)
{
    static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");
    size_t typeSize = sizeof(T);

    if (offset + typeSize > data.size())
        throw std::runtime_error("Data Packet Error: offset superior to packet size."); // Check pour ne pas lire au-delà du packet
    T value;
    
    std::memcpy(&value, data.data() + offset, typeSize); // Memcpy va reconstruire la valeur brute en valeur du type T dans la mem locale
    offset += typeSize; // On update l'offset
    return value;
}

std::string decodeStrFromVec(const std::vector<uint8_t> &data, size_t &offset)
{
    uint32_t strSize = decodeDataFromVec<uint32_t>(data, offset); // On récup la size de la str pour le offset et la lecture jusqu'à it + size

    if (offset + strSize > data.size())
        throw std::runtime_error("Data Packet Error: offset superior to packet size.");

    std::string str(reinterpret_cast<const char *>(data.data() + offset), strSize);
    offset += strSize;
    return str;
}

}


#endif /* !PACKET_HPP_ */
