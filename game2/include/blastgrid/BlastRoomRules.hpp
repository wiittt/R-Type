/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** BlastRoomRules
*/

#ifndef BLASTGRID_ROOMRULES_HPP_
#define BLASTGRID_ROOMRULES_HPP_

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "blastgrid/BlastServer.hpp"
#include "blastgrid/Protocol.hpp"
#include "engine/network/Packet.hpp"

namespace blastgrid {

struct BlastRoomRules {
    using Game = BlastServer;
    using RoomInfo = blastPacket::RoomInfo;

    static constexpr std::size_t MAX_ROOMS = 8;
    static constexpr uint8_t MAX_PLAYERS = BlastServer::MAX_PLAYERS;
    static constexpr std::chrono::seconds TIMEOUT{5};
    static constexpr std::chrono::seconds NETWORK_IDLE_TIMEOUT{10};

    static constexpr uint8_t CONNECT = static_cast<uint8_t>(blastPacket::OpCode::CONNECT_REQUEST);
    static constexpr uint8_t LIST_ROOMS = static_cast<uint8_t>(blastPacket::OpCode::LIST_ROOMS);
    static constexpr uint8_t ROOM_LIST = static_cast<uint8_t>(blastPacket::OpCode::ROOM_LIST);
    static constexpr uint8_t CREATE_ROOM = static_cast<uint8_t>(blastPacket::OpCode::CREATE_ROOM);
    static constexpr uint8_t JOIN_ROOM = static_cast<uint8_t>(blastPacket::OpCode::JOIN_ROOM);
    static constexpr uint8_t LEAVE_ROOM = static_cast<uint8_t>(blastPacket::OpCode::LEAVE_ROOM);
    static constexpr uint8_t DISCONNECT = static_cast<uint8_t>(blastPacket::OpCode::DISCONNECT);
    static constexpr uint8_t REJECT = static_cast<uint8_t>(blastPacket::OpCode::CONNECT_REJECT);
    static constexpr uint8_t ROOM_JOIN = static_cast<uint8_t>(blastPacket::OpCode::CONNECT_REQUEST);
    static constexpr uint8_t ROOM_LEAVE = static_cast<uint8_t>(blastPacket::OpCode::DISCONNECT);

    static bool joinable(const BlastServer &game)
    {
        return game.getPhase() == blastPacket::Phase::WAITING;
    }

    static RoomInfo roomInfo(uint8_t id, uint8_t players, const BlastServer &game)
    {
        return RoomInfo{id, players, game.getPhase()};
    }

    static void writeRoomList(engine::net::Packet &packet, const std::vector<RoomInfo> &rooms)
    {
        blastPacket::writeRoomList(packet, rooms);
    }
};

}

#endif
