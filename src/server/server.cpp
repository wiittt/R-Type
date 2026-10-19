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
#include <span>
#include <string>
#include <thread>
#include "server/NetworkServer.hpp"
#include "server/PacketsQueue.hpp"
#include "server/smash/SmashServer.hpp"

static constexpr uint16_t DEFAULT_PORT = 4242;
static std::atomic<bool> stopRequested{false}; // NOLINT(cppcoreguidelines-avoid-non-const-global-variables): set by the signal handler

static void onSignal(int /*signal*/)
{
    stopRequested = true;
}

static void runGame(SmashServer &server)
{
    try {
        server.run();
    } catch (const std::exception &e) {
        std::cerr << "Game thread error: " << e.what() << "\n";
        stopRequested = true;
    }
}

// Thread 1 (main): owns the queue, waits for Ctrl+C and stops everything
// Thread 2: NetworkServer, receives and sends the packets
// Thread 3: SmashServer, game logic
int main(int ac, char **av)
{
    std::span<char *> args(av, static_cast<std::size_t>(ac));

    try {
        uint16_t port = args.size() > 1 ? static_cast<uint16_t>(std::stoi(args[1])) : DEFAULT_PORT;
        PacketsQueue<smashPacket::Packet> packetsQueue;
        NetworkServer network(port, packetsQueue);
        SmashServer server(packetsQueue, network);

        std::signal(SIGINT, onSignal);
        std::signal(SIGTERM, onSignal);

        network.start();
        std::thread gameThread(runGame, std::ref(server));
        std::cout << "Server listening on port " << port << "\n";

        while (!stopRequested) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        std::cout << "Stopping server\n";
        server.stop();
        gameThread.join();
        network.stop();
    } catch (const std::exception &e) {
        std::cerr << "Error: " << e.what() << "\n";
        std::cerr << "Usage: " << args[0] << " [port]\n";
        return 84;
    }
    return 0;
}
