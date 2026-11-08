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

namespace engine::net {

constexpr size_t PACKET_ERROR = 84;
constexpr size_t PACKET_SUCCESS = 0;

// Sous le MTU (1500 octets) pour éviter la fragmentation IP. Même limite pour le client et le serveur.
constexpr size_t MAX_PACKET_SIZE = 1400;

// Chaque datagramme commence par son numéro de séquence (u16), ajouté et retiré par le moteur
constexpr size_t SEQUENCE_SIZE = sizeof(uint16_t);
constexpr size_t MIN_PACKET_SIZE = SEQUENCE_SIZE + 1;

// true si a a été envoyé après b. Le compteur repart à 0 après 65535 : on compare la distance
inline bool isNewerSequence(uint16_t a, uint16_t b)
{
    uint16_t distance = static_cast<uint16_t>(a - b);

    return distance != 0 && distance < 0x8000;
}

// Les octets d'un datagramme et le client qui l'envoie / le reçoit.
// Ce que contiennent les octets dépend du jeu (pour le Smash : protocol/Protocol.hpp).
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
        uint16_t getSequence() const; // celui du datagramme reçu
        size_t getOffset() const;
        void resetOffset();
        void clear();

        // Datagramme = numéro de séquence + données. fromDatagram throw si size < SEQUENCE_SIZE
        std::vector<uint8_t> toDatagram(uint16_t sequence) const;
        static Packet fromDatagram(int clientId, const uint8_t *datagram, size_t size);

    private:
        int _clientId;
        std::vector<uint8_t> _data;
        size_t _offset;
        uint16_t _sequence = 0;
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
