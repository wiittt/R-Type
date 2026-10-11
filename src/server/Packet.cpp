/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** Packets
*/

#include "../../include/server/Packet.hpp"

template <typename T>
int smashPacket::encodeAndPushDataToVec(std::vector<uint8_t> &data, const T &value)
{
    static_assert(std::is_trivially_copyable_v<T>, "Data Packet Error: T must be trivially copyable"); // Vérifie que le type T peut être copié, effectué lors de la compil
    const uint8_t *rawBytes = reinterpret_cast<const uint8_t *>(&value);
    
    data.insert(data.end(), rawBytes, rawBytes + sizeof(T));
    return PACKET_SUCCESS;
}

void smashPacket::encodeStringToVec(std::vector<uint8_t> &data, const std::string &str) {
    uint32_t size = static_cast<uint32_t>(str.size());

    smashPacket::encodeAndPushDataToVec<uint32_t>(data, size); // Stockage de la taille de la str, pour le offset lors du parsing à la reception

    const uint8_t *strBytes = reinterpret_cast<const uint8_t *>(str.data()); // On se cale sur l'endroit où est stocké la valeur, et on copie sa data en brut (pas l'adresse mémoire)
    data.insert(data.end(), strBytes, strBytes + size); // strBytes est l'itérateur du début, puis on lit jusqu'à it + size
}


template <typename T>
T smashPacket::decodeDataFromVec(const std::vector<uint8_t> &data, size_t &offset)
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

std::string smashPacket::decodeStrFromVec(const std::vector<uint8_t> &data, size_t &offset)
{
    uint32_t strSize = smashPacket::decodeDataFromVec<uint32_t>(data, offset); // On récup la size de la str pour le offset et la lecture jusqu'à it + size

    if (offset + strSize > data.size())
        throw std::runtime_error("Data Packet Error: offset superior to packet size.");

    std::string str(reinterpret_cast<const char *>(data.data() + offset), strSize);
    offset += strSize;
    return str;
}
