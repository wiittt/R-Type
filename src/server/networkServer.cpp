/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** NetworkServer
*/

#include "NetworkServer.hpp"
#include <deque>
#include <iostream>
#include <memory>

// Cycle de vie

NetworkServer::NetworkServer(uint16_t port, PacketsQueue<smashPacket::Packet> &packetsQueue)
    : _socket(_ioContext, asio::ip::udp::endpoint(asio::ip::udp::v4(), port)),
      _packetsQueue(packetsQueue)
{
    // Peut lever une exception si le port est déjà utilisé : à catch dans le main.
}

NetworkServer::~NetworkServer()
{
    stop();
}

void NetworkServer::start()
{
    if (_running.exchange(true))
        return;
    _ioContext.restart();
    //startReceive();
    _networkThread = std::thread([this]() { runNetworkThread(); });
}

void NetworkServer::stop()
{
    if (!_running.exchange(false))
        return;
    _ioContext.stop();
    if (_networkThread.joinable())
        _networkThread.join();
}

void NetworkServer::runNetworkThread()
{
    // Sécurité : une exception ne doit jamais kill le serveur.
    while (_running) {
        try {
            _ioContext.run();
            break;
        } catch (const std::exception &e) {
            std::cerr << "[NetworkServer] Exception in network thread: " << e.what() << std::endl;
        } catch (...) {
            std::cerr << "[NetworkServer] Unknown exception in network thread" << std::endl;
        }
    }
}

// Stats

NetworkStats NetworkServer::getStats() const
{
    return NetworkStats{
        _packetsIn.load(), _packetsOut.load(),
        _bytesIn.load(), _bytesOut.load(),
        _packetsDropped.load()
    };
}