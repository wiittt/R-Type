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
#include <type_traits>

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

class Packet {
    public:
        Packet(int clientId = -1);
        Packet(int clientId, const std::vector<uint8_t> &data);
        ~Packet() = default;

        // Encodage
        template <typename T>
        int encodeAndPushData(const T &value);
        void encodeAndPushString(const std::string &str);

        // décodage
        template <typename T>
        T decodeData();
        std::string decodeStr();

        int getClientId() const;
        void setClientId(int clientId);
        const std::vector<uint8_t> &getData() const;
        size_t getOffset() const;
        void resetOffset();
        void clear();

    private:
        int _clientId;
        std::vector<uint8_t> _data;
        size_t _offset;
};

template <typename T>
int Packet::encodeAndPushData(const T &value)
{
    static_assert(std::is_trivially_copyable_v<T>, "Data Packet Error: T must be trivially copyable"); // Vérifie que le type T peut être copié, effectué lors de la compil
    const uint8_t *rawBytes = reinterpret_cast<const uint8_t *>(&value);

    _data.insert(_data.end(), rawBytes, rawBytes + sizeof(T));
    return PACKET_SUCCESS;
}

template <typename T>
T Packet::decodeData()
{
    static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");
    size_t typeSize = sizeof(T);

    if (_offset + typeSize > _data.size())
        throw std::runtime_error("Data Packet Error: offset superior to packet size."); // Check pour ne pas lire au-delà du packet
    T value;

    std::memcpy(&value, _data.data() + _offset, typeSize); // Memcpy va reconstruire la valeur brute en valeur du type T dans la mem locale
    _offset += typeSize; // On update l'offset
    return value;
}

}

#endif /* !PACKET_HPP_ */
