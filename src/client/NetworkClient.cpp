/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** NetworkClient
*/

#include "client/NetworkClient.hpp"
#include <iostream>

// a packet that only contains its opcode
static Packet makePacket(OpCode opcode)
{
    Packet packet;

    packet.encodeAndPushData(opcode);
    return packet;
}

NetworkClient::NetworkClient() : _socket(_io)
{
}

NetworkClient::~NetworkClient()
{
    disconnect();
}

bool NetworkClient::connect(const std::string &host, unsigned short port)
{
    try {
        asio::ip::udp::resolver resolver(_io);
        _server = *resolver.resolve(asio::ip::udp::v4(), host, std::to_string(port)).begin();

        _socket.open(asio::ip::udp::v4());
        _socket.bind(asio::ip::udp::endpoint(asio::ip::udp::v4(), 0));
    } catch (const std::exception &error) {
        std::cerr << "[NetworkClient] " << error.what() << std::endl;
        return false;
    }
    _connected = true;
    return true;
}

void NetworkClient::sendConnectRequest()
{
    send(makePacket(OpCode::CONNECT_REQUEST));
}

void NetworkClient::sendReady()
{
    send(makePacket(OpCode::PLAYER_READY));
}

void NetworkClient::sendInput(uint8_t buttons)
{
    Packet packet = makePacket(OpCode::PLAYER_INPUT);

    packet.encodeAndPushData(buttons);
    send(packet);
}

void NetworkClient::send(const Packet &packet)
{
    if (!_connected)
        return;

    asio::error_code error;
    _socket.send_to(asio::buffer(packet.getData()), _server, 0, error);
    if (error)
        std::cerr << "[NetworkClient] Send error: " << error.message() << std::endl;
}

std::vector<Packet> NetworkClient::receiveAll()
{
    std::vector<Packet> packets;
    asio::error_code error;

    if (!_connected)
        return packets;

    // read packets as long as some are waiting without ever blocking
    while (_socket.available(error) > 0) {
        std::vector<uint8_t> data(MAX_PACKET_SIZE);
        asio::ip::udp::endpoint sender;
        std::size_t size = _socket.receive_from(asio::buffer(data), sender, 0, error);

        if (error)
            break;
        // only keep packets from our server
        if (sender != _server || size == 0)
            continue;
        data.resize(size);
        packets.emplace_back(0, data);
    }
    return packets;
}

void NetworkClient::disconnect()
{
    if (!_connected)
        return;

    // tell the server that we leave
    send(makePacket(OpCode::DISCONNECT));
    _connected = false;

    asio::error_code error;
    _socket.close(error);
}