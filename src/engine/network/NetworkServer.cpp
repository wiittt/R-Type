/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** NetworkServer
*/

#include "engine/network/NetworkServer.hpp"
#include <deque>
#include <iostream>
#include <memory>

namespace engine::net {

// Cycle de vie

NetworkServer::NetworkServer(uint16_t port, std::size_t maxClients, std::chrono::seconds idleTimeout)
    : _socket(_ioContext, asio::ip::udp::endpoint(asio::ip::udp::v4(), port)),
      _maxClients(maxClients), _idleTimeout(idleTimeout)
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
    startReceive();
    _networkThread = std::thread([this]() { runNetworkThread(); });
}

void NetworkServer::stop()
{
    if (!_running.exchange(false))
        return;
    _ioContext.stop();
    if (_networkThread.joinable())
        _networkThread.join();
    _socket.cancel();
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

// Réception

void NetworkServer::startReceive()
{
    _socket.async_receive_from(
        asio::buffer(_recvBuffer), _remoteEndpoint,
        [this](const asio::error_code &ec, std::size_t bytesRecvd) {
            handleReceive(ec, bytesRecvd);
        });
}

void NetworkServer::handleReceive(const asio::error_code &ec, std::size_t bytesRecvd)
{
    if (ec == asio::error::operation_aborted)
        return;

    if (ec) {
        // Windows : connection reset (ICMP port unreachable) et message_size sont bénins.
        bool benign = (ec == asio::error::connection_reset || ec == asio::error::message_size);

        if (!benign) {
            std::cerr << "[NetworkServer] Receive error: " << ec.message() << std::endl;
            if (_running)
                startReceive();
            return;
        }
        _packetsDropped++;
    } else if (bytesRecvd < MIN_PACKET_SIZE || bytesRecvd > MAX_PACKET_SIZE)
        _packetsDropped++;
    else {
        try {
            int clientId = getOrCreateClientId(_remoteEndpoint);

            if (clientId < 0) {
                _packetsDropped++;
            } else {
                _packetsQueue.pushToInQueue(Packet::fromDatagram(clientId, _recvBuffer.data(), bytesRecvd));
                _packetsIn++;
                _bytesIn += bytesRecvd;
            }
        } catch (const std::exception &e) {
            std::cerr << "[NetworkServer] Failed to queue packet: " << e.what() << std::endl;
            _packetsDropped++;
        }
    }
    if (_running)
        startReceive();
}

// Gestion des clients (thread réseau uniquement)

int NetworkServer::getOrCreateClientId(const asio::ip::udp::endpoint &endpoint)
{
    auto now = std::chrono::steady_clock::now();
    auto it = _endpointToId.find(endpoint);

    if (it != _endpointToId.end()) {
        it->second.lastSeen = now;
        return it->second.id;
    }
    if (_endpointToId.size() >= _maxClients)
        forgetIdleClients(now);
    if (_endpointToId.size() >= _maxClients)
        forgetOldestUnpinnedClient();
    if (_endpointToId.size() >= _maxClients)
        return -1;

    int clientId = _nextClientId++;

    _endpointToId.emplace(endpoint, ClientEntry{clientId, now});
    _idToEndpoint.emplace(clientId, endpoint);
    return clientId;
}

// Clear les clients qui idle sur le serveur et encombre des slots
void NetworkServer::forgetIdleClients(std::chrono::steady_clock::time_point now)
{
    for (auto it = _endpointToId.begin(); it != _endpointToId.end();) {
        if (now - it->second.lastSeen > _idleTimeout) {
            _idToEndpoint.erase(it->second.id);
            it = _endpointToId.erase(it);
        } else
            ++it;
    }
}

// Table toujours pleine : on oublie le client non épinglé muet depuis le plus longtemps.
// Un client épinglé (joueur dans une partie) ne l'est jamais : un flood d'adresses ne peut pas le chasser.
void NetworkServer::forgetOldestUnpinnedClient()
{
    auto oldest = _endpointToId.end();

    for (auto it = _endpointToId.begin(); it != _endpointToId.end(); ++it) {
        bool older = oldest == _endpointToId.end() || it->second.lastSeen < oldest->second.lastSeen;

        if (!it->second.pinned && older)
            oldest = it;
    }
    if (oldest == _endpointToId.end())
        return;
    _idToEndpoint.erase(oldest->second.id);
    _endpointToId.erase(oldest);
}

void NetworkServer::setPinned(int clientId, bool pinned)
{
    asio::post(_ioContext, [this, clientId, pinned]() {
        auto it = _idToEndpoint.find(clientId);

        if (it != _idToEndpoint.end())
            _endpointToId.at(it->second).pinned = pinned;
    });
}

void NetworkServer::removeClient(int clientId)
{
    asio::post(_ioContext, [this, clientId]() {
        auto it = _idToEndpoint.find(clientId);

        if (it == _idToEndpoint.end())
            return;
        _endpointToId.erase(it->second);
        _idToEndpoint.erase(it);
    });
}

// Échanges avec le thread de jeu

std::deque<Packet> NetworkServer::receiveAll()
{
    return _packetsQueue.popAllInQueue();
}

void NetworkServer::send(const Packet &packet)
{
    _packetsQueue.pushToOutQueue(packet);
}

// Envoi (appelé depuis le thread de jeu)

void NetworkServer::sendPendingPackets()
{
    if (!_running)
        return;

    std::deque<Packet> outgoing = _packetsQueue.popAllOutQueue();

    for (const auto &packet : outgoing) {
        const std::vector<uint8_t> &bytes = packet.getData();

        if (bytes.empty() || bytes.size() + SEQUENCE_SIZE > MAX_PACKET_SIZE) {
            _packetsDropped++;
            continue;
        }

        asio::post(_ioContext, [this, packet]() {
            auto it = _idToEndpoint.find(packet.getClientId());

            if (it == _idToEndpoint.end()) {
                _packetsDropped++;
                return;
            }
            // Numéroté ici, sur le thread réseau : plusieurs threads de jeu envoient au même client
            ClientEntry &client = _endpointToId.at(it->second);
            // Les données doivent survivre jusqu'à la fin de l'envoi asynchrone.
            auto data = std::make_shared<std::vector<uint8_t>>(packet.toDatagram(client.nextSequence++));

            _socket.async_send_to(asio::buffer(*data), it->second, [this, data](const asio::error_code &ec, std::size_t bytesSent) {
                    if (ec) {
                        std::cerr << "[NetworkServer] Send error: " << ec.message() << std::endl;
                        _packetsDropped++;
                        return;
                    }
                    _packetsOut++;
                    _bytesOut += bytesSent;
                });
        });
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

}