/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** server
*/

#include <atomic>
#include <charconv>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <iostream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include "engine/network/NetworkServer.hpp"
#include "engine/network/room/RoomManager.hpp"
#include "game/items_config.hpp"
#include "game/rules.hpp"
#include "server/room/SmashRoomRules.hpp"
#include "server/smash/SmashServer.hpp"

static constexpr uint16_t DEFAULT_PORT = 4242;
static constexpr const char *DEFAULT_RULES = "config/rules.json";
static constexpr const char *DEFAULT_ITEMS = "config/items.json";
static constexpr const char *DEFAULT_NAME = "r-type_server";
static constexpr std::size_t MAX_ARGS = 3; // [port] [rules.json] [items.json]
static constexpr int EXIT_ERROR = 84;
using RoomManager = engine::net::RoomManager<SmashRoomRules>;
static std::atomic<bool> stopRequested{false}; // NOLINT(cppcoreguidelines-avoid-non-const-global-variables): set by the signal handler

// What the command line asks for
struct ServerArgs {
    uint16_t port = DEFAULT_PORT;
    std::optional<std::string> rulesPath; // empty: config/rules.json if it exists
    std::optional<std::string> itemsPath; // empty: config/items.json if it exists
};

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
    out << "Usage: " << program << " [port] [rules.json] [items.json]\n"
        << "  port        UDP port to listen on, 1 to 65535 (default " << DEFAULT_PORT << ")\n"
        << "  rules.json  match rules (default " << DEFAULT_RULES << " if it exists)\n"
        << "  items.json  items of the fights (default " << DEFAULT_ITEMS << " if it exists, else none)\n";
}

// The whole text must be a number from 1 to 65535: "70000", "42abc", "-1", "+1" or "" are refused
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

static ServerArgs parseArgs(const std::vector<std::string> &args)
{
    ServerArgs parsed;

    if (args.size() > MAX_ARGS)
        throw std::invalid_argument("too many arguments");
    if (!args.empty())
        parsed.port = parsePort(args[0]);
    if (args.size() > 1) {
        if (args[1].empty())
            throw std::invalid_argument("the rules file path is empty");
        parsed.rulesPath = args[1];
    }
    if (args.size() > 2) {
        if (args[2].empty())
            throw std::invalid_argument("the items file path is empty");
        parsed.itemsPath = args[2];
    }
    return parsed;
}

// A rules file given on the command line must exist. Without one, config/rules.json is optional.
static game_rules loadRules(const std::optional<std::string> &path)
{
    if (path)
        return rules_loader::load_rules(*path);
    if (!std::filesystem::exists(DEFAULT_RULES)) {
        std::cout << "No " << DEFAULT_RULES << ", default rules used\n";
        return game_rules{};
    }
    return rules_loader::load_rules(DEFAULT_RULES);
}

// Same as the rules: a file given on the command line must exist. Without config/items.json, no items.
static items_config loadItems(const std::optional<std::string> &path)
{
    if (path)
        return items_loader::load_items(*path);
    if (!std::filesystem::exists(DEFAULT_ITEMS)) {
        std::cout << "No " << DEFAULT_ITEMS << ", no items\n";
        return items_config{};
    }
    return items_loader::load_items(DEFAULT_ITEMS);
}

static void printRules(const game_rules &rules)
{
    std::cout << "Rules: gravity " << rules.gravity << " px/s2, ";
    if (rules.end == match_end::LIVES)
        std::cout << rules.lives << " lives, last one standing wins\n";
    else
        std::cout << rules.time_limit << " s timer, best KOs - falls wins\n";
    std::cout << "Arena: " << rules.arena << "\n";
}

static void printItems(const items_config &items)
{
    if (items.items.empty()) {
        std::cout << "Items: none\n";
        return;
    }
    std::cout << "Items: ";
    for (std::size_t i = 0; i < items.items.size(); ++i)
        std::cout << (i == 0 ? "" : ", ") << items.items[i].name;
    std::cout << " (one every " << items.spawn.interval_min << " to " << items.spawn.interval_max
        << " s, " << items.spawn.max_active << " at most)\n";
}

static void runServer(const ServerArgs &args)
{
    game_rules rules = loadRules(args.rulesPath);
    items_config items = loadItems(args.itemsPath);

    SmashServer::setRules(rules); // before any room exists
    SmashServer::setItems(items);
    printRules(rules);
    printItems(items);
    engine::net::NetworkServer network(args.port, RoomManager::MAX_CLIENTS, SmashRoomRules::NETWORK_IDLE_TIMEOUT);
    RoomManager rooms(network);
    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);

    network.start();
    std::thread roomsThread(runRooms, std::ref(rooms));
    std::cout << "Server listening on port " << args.port << "\n";

    while (!stopRequested) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    std::cout << "Stopping server\n";
    rooms.stop();
    roomsThread.join();
    network.stop();
}

int main(int ac, char **av)
{
    const char *program = ac > 0 ? av[0] : DEFAULT_NAME;
    std::vector<std::string> args(av + (ac > 0 ? 1 : 0), av + ac);
    ServerArgs parsed;

    if (args.size() == 1 && (args[0] == "-h" || args[0] == "--help")) {
        printUsage(std::cout, program);
        return 0;
    }
    try {
        parsed = parseArgs(args);
    } catch (const std::invalid_argument &e) {
        std::cerr << "Error: " << e.what() << "\n";
        printUsage(std::cerr, program);
        return EXIT_ERROR;
    }
    try {
        runServer(parsed);
    } catch (const std::exception &e) {
        std::cerr << "Error: " << e.what() << "\n";
        return EXIT_ERROR;
    }
    return 0;
}
