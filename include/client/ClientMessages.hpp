/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** ClientMessages
*/

#pragma once

#include <cstdint>
#include "engine/network/NetworkClient.hpp"

// messages the client sends to the server, see docs/Protocol.md
void sendConnectRequest(engine::net::NetworkClient &network);
void sendCreateRoom(engine::net::NetworkClient &network);
void sendJoinRoom(engine::net::NetworkClient &network, uint8_t roomId);
// for skins the character chosen on the selection screen, sent with PLAYER_READY
void sendReady(engine::net::NetworkClient &network, uint8_t skin);
void sendInput(engine::net::NetworkClient &network, uint8_t buttons);
void sendDisconnect(engine::net::NetworkClient &network);