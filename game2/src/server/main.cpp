/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** main
*/

#include <atomic>
#include <charconv>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <functional>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include "blastgrid/Arena.hpp"
#include "blastgrid/BlastRoomRules.hpp"
#include "blastgrid/BlastServer.hpp"
#include "engine/network/NetworkServer.hpp"
#include "engine/network/room/RoomManager.hpp"

using blastgrid::BlastRoomRules;
using RoomManager = engine::net::RoomManager<BlastRoomRules>;

static constexpr uint16_t DEFAULT_PORT = 4243;
static constexpr const char *DEFAULT_ARENAS = "game2/arenas";
static constexpr std::size_t MAX_ARGS = 2;
static constexpr int EXIT_ERROR = 84;
static std::atomic<bool> stopRequested{false};

static void onSignal(int)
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

static void printUsage(std::ostream &out, const char *program)
{
    out << "Usage: " << program << " [port] [arenas directory]\n"
        << "  port              UDP port to listen on, 1 to 65535 (default " << DEFAULT_PORT << ")\n"
        << "  arenas directory  the .json arenas, one per round in file name order (default " << DEFAULT_ARENAS << ")\n";
}

static uint16_t parsePort(const std::string &text)
{
    unsigned long value = 0;
    const char *end = text.data() + text.size();
    auto [last, error] = std::from_chars(text.data(), end, value);

    if (text.empty() || error != std::errc() || last != end
        || value == 0 || value > std::numeric_limits<uint16_t>::max())
        throw std::invalid_argument("invalid port \"" + text + "\": expected a number from 1 to 65535");
    return static_cast<uint16_t>(value);
}

static void runServer(uint16_t port, const std::string &arenasDirectory)
{
    std::vector<blastgrid::arena> arenas = blastgrid::arena_loader::load_arenas(arenasDirectory);

    blastgrid::BlastServer::setArenas(arenas);
    std::cout << arenas.size() << " arena(s) loaded from " << arenasDirectory << "\n";
    engine::net::NetworkServer network(port, RoomManager::MAX_CLIENTS, BlastRoomRules::NETWORK_IDLE_TIMEOUT);
    RoomManager rooms(network);
    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);

    network.start();
    std::thread roomsThread(runRooms, std::ref(rooms));
    std::cout << "Blast Grid server listening on port " << port << std::endl;

    while (!stopRequested)
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    std::cout << "Stopping server\n";
    rooms.stop();
    roomsThread.join();
    network.stop();
}

int main(int ac, char **av)
{
    const char *program = ac > 0 ? av[0] : "blastgrid_server";
    std::vector<std::string> args(av + (ac > 0 ? 1 : 0), av + ac);
    uint16_t port = DEFAULT_PORT;
    std::string arenasDirectory = DEFAULT_ARENAS;

    if (args.size() == 1 && (args[0] == "-h" || args[0] == "--help")) {
        printUsage(std::cout, program);
        return 0;
    }
    try {
        if (args.size() > MAX_ARGS)
            throw std::invalid_argument("too many arguments");
        if (!args.empty())
            port = parsePort(args[0]);
        if (args.size() > 1)
            arenasDirectory = args[1];
    } catch (const std::invalid_argument &e) {
        std::cerr << "Error: " << e.what() << "\n";
        printUsage(std::cerr, program);
        return EXIT_ERROR;
    }
    try {
        runServer(port, arenasDirectory);
    } catch (const std::exception &e) {
        std::cerr << "Error: " << e.what() << "\n";
        return EXIT_ERROR;
    }
    return 0;
}
