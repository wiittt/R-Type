/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** Packets
*/

#include "engine/network/Packet.hpp"

// Constructor / destructor
engine::net::Packet::Packet(int clientId)
    : _clientId(clientId), _data(), _offset(0)
{
}

engine::net::Packet::Packet(int clientId, const std::vector<uint8_t> &data)
    : _clientId(clientId), _data(data), _offset(0)
{
}

// Functions
void engine::net::Packet::encodeAndPushString(const std::string &str)
{
    uint32_t size = static_cast<uint32_t>(str.size());

    encodeAndPushData<uint32_t>(size); // Stockage de la taille de la str, pour le offset lors du parsing à la reception

    const uint8_t *strBytes = reinterpret_cast<const uint8_t *>(str.data()); // On se cale sur l'endroit où est stocké la valeur, et on copie sa data en brut (pas l'adresse mémoire)
    _data.insert(_data.end(), strBytes, strBytes + size); // strBytes est l'itérateur du début, puis on lit jusqu'à it + size
}

std::string engine::net::Packet::decodeStr()
{
    uint32_t strSize = decodeData<uint32_t>(); // On récup la size de la str pour le offset et la lecture jusqu'à it + size

    if (_offset + strSize > _data.size())
        throw std::runtime_error("Data Packet Error: offset superior to packet size.");

    std::string str(reinterpret_cast<const char *>(_data.data() + _offset), strSize);
    _offset += strSize;
    return str;
}


// Datagrams
std::vector<uint8_t> engine::net::Packet::toDatagram(uint16_t sequence) const
{
    std::vector<uint8_t> datagram(SEQUENCE_SIZE);

    std::memcpy(datagram.data(), &sequence, SEQUENCE_SIZE);
    datagram.insert(datagram.end(), _data.begin(), _data.end());
    return datagram;
}

engine::net::Packet engine::net::Packet::fromDatagram(int clientId, const uint8_t *datagram, size_t size)
{
    if (size < SEQUENCE_SIZE)
        throw std::runtime_error("Data Packet Error: datagram too short.");
    Packet packet(clientId, std::vector<uint8_t>(datagram + SEQUENCE_SIZE, datagram + size));

    std::memcpy(&packet._sequence, datagram, SEQUENCE_SIZE);
    return packet;
}


// getters
int engine::net::Packet::getClientId() const
{
    return _clientId;
}

const std::vector<uint8_t> &engine::net::Packet::getData() const
{
    return _data;
}

uint16_t engine::net::Packet::getSequence() const
{
    return _sequence;
}

size_t engine::net::Packet::getOffset() const
{
    return _offset;
}

// setter
void engine::net::Packet::setClientId(int clientId)
{
    _clientId = clientId;
}


// resets
void engine::net::Packet::resetOffset()
{
    _offset = 0;
}

void engine::net::Packet::clear()
{
    _data.clear();
    _offset = 0;
}
