/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** server
*/

#include <atomic>
#include <chrono>
#include <csignal>
#include <functional>
#include <iostream>
#include <string>
#include <thread>
#include "server/NetworkServer.hpp"
#include "server/PacketsQueue.hpp"
#include "server/room/RoomManager.hpp"

static constexpr uint16_t DEFAULT_PORT = 4242;
static std::atomic<bool> stopRequested{false}; // NOLINT(cppcoreguidelines-avoid-non-const-global-variables): set by the signal handler

static void onSignal(int /*signal*/)
{
    stopRequested = true;
}

static void runRooms(RoomManager &rooms)
{
    try {
        rooms.run();
    } catch (const std::exception &e) {
        std::cerr << "Room manager error: " << e.what() << "\n";
        stopRequested = true;
    }
}

// Thread 1 (main): owns the queue, waits for Ctrl+C and stops everything
// Thread 2: NetworkServer, receives and sends the packets
// Thread 3: RoomManager, lobby, gives the packets to the rooms
// Threads 4+: one SmashServer per room, game logic
int main(int ac, char **av)
{
    try {
        uint16_t port = DEFAULT_PORT;

        if (ac > 1) {
            port = static_cast<uint16_t>(std::stoi(av[1]));
        }
        PacketsQueue<smashPacket::Packet> packetsQueue;
        NetworkServer network(port, packetsQueue);
        RoomManager rooms(packetsQueue, network);
        std::signal(SIGINT, onSignal);
        std::signal(SIGTERM, onSignal);

        network.start();
        std::thread roomsThread(runRooms, std::ref(rooms));
        std::cout << "Server listening on port " << port << "\n";

        while (!stopRequested) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        std::cout << "Stopping server\n";
        rooms.stop();
        roomsThread.join(); // the rooms are stopped before it returns
        network.stop();
    } catch (const std::exception &e) {
        std::cerr << "Error: " << e.what() << "\n";
        std::cerr << "Usage: " << av[0] << " [port]\n";
        return 84;
    }
    return 0;
}
