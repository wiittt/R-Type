/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** NetworkClient
*/

#pragma once

#include <asio.hpp>
#include <cstdint>
#include <string>
#include <vector>
#include "engine/network/Packet.hpp"

namespace engine::net {

// talks to one server in UDP: the game only sends and reads Packets
// no thread the game reads the received packets itself every frame
class NetworkClient {
public:
    NetworkClient();
    ~NetworkClient();

    NetworkClient(const NetworkClient &) = delete;
    NetworkClient &operator=(const NetworkClient &) = delete;

    // find the server and open the socket false if it fails
    bool connect(const std::string &host, unsigned short port);

    // sends the packet to the server right away
    void send(const Packet &packet);

    // every packet arrived from the server since the last call
    std::vector<Packet> receiveAll();

    // close the socket. The engine does not know the game's messages:
    // to tell the server that we leave, the game sends its own message before
    void close();

private:
    asio::io_context _io;
    asio::ip::udp::socket _socket;
    asio::ip::udp::endpoint _server;
    bool _connected = false;
    uint16_t _nextSequence = 0; // number of the next datagram sent to the server
};

}
