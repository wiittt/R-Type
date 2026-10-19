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
#include "protocol/Packet.hpp"
#include "protocol/Protocol.hpp"

using smashPacket::OpCode;
using smashPacket::Packet;

// talks to the server in UDP with the protocol of docs/Protocol.md
// no thread the game reads the received packets itself every frame
class NetworkClient {
public:
    // same limit as the server
    static constexpr std::size_t MAX_PACKET_SIZE = 1400;

    NetworkClient();
    ~NetworkClient();

    // find the server and open the socket false if it fails
    bool connect(const std::string &host, unsigned short port);

    // messages of the protocol
    void sendConnectRequest();
    void sendReady();
    void sendInput(uint8_t buttons);

    // every packet arrived since the last call
    std::vector<Packet> receiveAll();

    // send DISCONNECT and close the socket
    void disconnect();

private:
    void send(const Packet &packet);

    asio::io_context _io;
    asio::ip::udp::socket _socket;
    asio::ip::udp::endpoint _server;
    bool _connected = false;
};