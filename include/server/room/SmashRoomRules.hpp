/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** SmashRoomRules
*/

#ifndef SMASHROOMRULES_HPP_
#define SMASHROOMRULES_HPP_

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "engine/network/Packet.hpp"
#include "protocol/Protocol.hpp"
#include "server/smash/SmashServer.hpp"

// Smash game rules for engine
struct SmashRoomRules {
    using Game = SmashServer;
    using RoomInfo = smashPacket::RoomInfo;

    static constexpr std::size_t MAX_ROOMS = 8; // one thread each
    static constexpr uint8_t MAX_PLAYERS = SmashServer::MAX_PLAYERS;
    static constexpr std::chrono::seconds TIMEOUT{5};
    static constexpr std::chrono::seconds NETWORK_IDLE_TIMEOUT{10};

    // opcodes
    static constexpr uint8_t CONNECT = static_cast<uint8_t>(smashPacket::OpCode::CONNECT_REQUEST);
    static constexpr uint8_t LIST_ROOMS = static_cast<uint8_t>(smashPacket::OpCode::LIST_ROOMS);
    static constexpr uint8_t ROOM_LIST = static_cast<uint8_t>(smashPacket::OpCode::ROOM_LIST);
    static constexpr uint8_t CREATE_ROOM = static_cast<uint8_t>(smashPacket::OpCode::CREATE_ROOM);
    static constexpr uint8_t JOIN_ROOM = static_cast<uint8_t>(smashPacket::OpCode::JOIN_ROOM);
    static constexpr uint8_t LEAVE_ROOM = static_cast<uint8_t>(smashPacket::OpCode::LEAVE_ROOM);
    static constexpr uint8_t DISCONNECT = static_cast<uint8_t>(smashPacket::OpCode::DISCONNECT);
    static constexpr uint8_t REJECT = static_cast<uint8_t>(smashPacket::OpCode::CONNECT_REJECT);
    static constexpr uint8_t ROOM_JOIN = static_cast<uint8_t>(smashPacket::OpCode::CONNECT_REQUEST);
    static constexpr uint8_t ROOM_LEAVE = static_cast<uint8_t>(smashPacket::OpCode::DISCONNECT);

    static_assert(SmashServer::TIMEOUT < TIMEOUT, "the room must notice a silent player first");

    // Nobody joins once the match started
    static bool joinable(const SmashServer &game)
    {
        return game.getPhase() == smashPacket::MatchPhase::WAITING;
    }

    static RoomInfo roomInfo(uint8_t id, uint8_t players, const SmashServer &game)
    {
        return RoomInfo{id, players, game.getPhase()};
    }

    static void writeRoomList(engine::net::Packet &packet, const std::vector<RoomInfo> &rooms)
    {
        smashPacket::writeRoomList(packet, rooms);
    }
};

#endif /* !SMASHROOMRULES_HPP_ */
