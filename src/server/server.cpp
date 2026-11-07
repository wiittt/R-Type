/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** server
*/

#include <atomic>
#include <chrono>
#include <csignal>
#include <filesystem>
#include <functional>
#include <iostream>
#include <string>
#include <thread>
#include "engine/network/NetworkServer.hpp"
#include "engine/network/room/RoomManager.hpp"
#include "game/rules.hpp"
#include "server/room/SmashRoomRules.hpp"
#include "server/smash/SmashServer.hpp"

static constexpr uint16_t DEFAULT_PORT = 4242;
static constexpr const char *DEFAULT_RULES = "config/rules.json";
using RoomManager = engine::net::RoomManager<SmashRoomRules>;
static std::atomic<bool> stopRequested{false}; // NOLINT(cppcoreguidelines-avoid-non-const-global-variables): set by the signal handler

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

// A rules file given on the command line must exist. Without one, config/rules.json is optional.
static game_rules loadRules(int ac, char **av)
{
    if (ac > 2)
        return rules_loader::load_rules(av[2]);
    if (!std::filesystem::exists(DEFAULT_RULES)) {
        std::cout << "No " << DEFAULT_RULES << ", default rules used\n";
        return game_rules{};
    }
    return rules_loader::load_rules(DEFAULT_RULES);
}

static void printRules(const game_rules &rules)
{
    std::cout << "Rules: gravity " << rules.gravity << " px/s2, ";
    if (rules.end == match_end::LIVES)
        std::cout << rules.lives << " lives, last one standing wins\n";
    else
        std::cout << rules.time_limit << " s timer, best KOs - falls wins\n";
}

int main(int ac, char **av)
{
    try {
        uint16_t port = DEFAULT_PORT;

        if (ac > 1) {
            port = static_cast<uint16_t>(std::stoi(av[1]));
        }
        game_rules rules = loadRules(ac, av);
        SmashServer::setRules(rules); // before any room exists
        printRules(rules);
        engine::net::NetworkServer network(port, RoomManager::MAX_CLIENTS, SmashRoomRules::NETWORK_IDLE_TIMEOUT);
        RoomManager rooms(network);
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
        roomsThread.join();
        network.stop();
    } catch (const std::exception &e) {
        std::cerr << "Error: " << e.what() << "\n";
        std::cerr << "Usage: " << av[0] << " [port] [rules.json]\n";
        return 84;
    }
    return 0;
}
