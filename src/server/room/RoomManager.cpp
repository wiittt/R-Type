/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** RoomManager
*/

#include "server/room/RoomManager.hpp"
#include <iostream>
#include <thread>

RoomManager::RoomManager(PacketsQueue<smashPacket::Packet> &packetsQueue, NetworkServer &network)
    : _packetsQueue(packetsQueue), _network(network)
{
}


// Manager loop
void RoomManager::run()
{
    while (_running) {
        handlePackets();
        checkTimeouts();
        removeEmptyRooms();
        _network.sendPendingPackets();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    _rooms.clear(); // stops every room
}

void RoomManager::stop()
{
    _running = false;
}



// Rooms
void RoomManager::removeEmptyRooms()
{
    for (auto it = _rooms.begin(); it != _rooms.end();) {
        if (countPlayers((*it)->id) == 0) {
            std::cout << "Room " << static_cast<int>((*it)->id) << " closed\n";
            it = _rooms.erase(it);
        } else
            ++it;
    }
}

Room *RoomManager::findRoom(int roomId)
{
    for (const auto &room : _rooms) {
        if (room->id == roomId)
            return room.get();
    }
    return nullptr;
}



// The smallest id no room uses or -1 if MAX_ROOMS is reached
int RoomManager::findFreeRoomId() const
{
    for (int roomId = 0; roomId < MAX_ROOMS; ++roomId) {
        bool used = false;

        for (const auto &room : _rooms) {
            if (room->id == roomId) {
                used = true;
            }
        }
        if (!used) {
            return roomId;
        }
    }
    return -1;
}

uint8_t RoomManager::countPlayers(uint8_t roomId) const
{
    uint8_t count = 0;

    for (const auto &entry : _clients) {
        if (entry.second.room == roomId)
            ++count;
    }
    return count;
}
