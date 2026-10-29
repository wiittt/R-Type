/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** ClientMessages
*/

#pragma once

#include <cstdint>

namespace engine::net {
    class NetworkClient;
}

// the messages of docs/Protocol/Protocol.md that the client sends
// the engine's NetworkClient carries them, it does not know what they mean
void sendConnectRequest(engine::net::NetworkClient &network);
void sendReady(engine::net::NetworkClient &network);
void sendInput(engine::net::NetworkClient &network, uint8_t buttons);

// tells the server that we leave (the socket stays open: close it after)
void sendDisconnect(engine::net::NetworkClient &network);
