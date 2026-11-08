/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** main
*/

#include <charconv>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
#include "blastgrid/client/BlastClient.hpp"
#include "engine/config/config_loader.hpp"

static constexpr const char *DEFAULT_HOST = "127.0.0.1";
static constexpr uint16_t DEFAULT_PORT = 4243;
static constexpr const char *DEFAULT_CONFIG = "game2/config/client.json";
static constexpr std::size_t MAX_ARGS = 3;
static constexpr int EXIT_ERROR = 84;

static void printUsage(std::ostream &out, const char *program)
{
    out << "Usage: " << program << " [host] [port] [config.json]\n"
        << "  host         server address (default " << DEFAULT_HOST << ")\n"
        << "  port         server UDP port, 1 to 65535 (default " << DEFAULT_PORT << ")\n"
        << "  config.json  camera, keys and textures (default " << DEFAULT_CONFIG << " if it exists)\n";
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

static engine_config loadConfig(const std::vector<std::string> &args)
{
    if (args.size() > 2)
        return config_loader::load_config(args[2]);
    if (!std::filesystem::exists(DEFAULT_CONFIG)) {
        std::cout << "No " << DEFAULT_CONFIG << ": default camera and keys, rectangles instead of sprites\n";
        return engine_config{};
    }
    return config_loader::load_config(DEFAULT_CONFIG);
}

int main(int ac, char **av)
{
    const char *program = ac > 0 ? av[0] : "blastgrid_client";
    std::vector<std::string> args(av + (ac > 0 ? 1 : 0), av + ac);
    std::string host = DEFAULT_HOST;
    uint16_t port = DEFAULT_PORT;

    if (args.size() == 1 && (args[0] == "-h" || args[0] == "--help")) {
        printUsage(std::cout, program);
        return 0;
    }
    try {
        if (args.size() > MAX_ARGS)
            throw std::invalid_argument("too many arguments");
        if (!args.empty())
            host = args[0];
        if (args.size() > 1)
            port = parsePort(args[1]);
    } catch (const std::invalid_argument &e) {
        std::cerr << "Error: " << e.what() << "\n";
        printUsage(std::cerr, program);
        return EXIT_ERROR;
    }
    try {
        blastgrid::BlastClient client(host, port, loadConfig(args));

        client.run();
    } catch (const std::exception &e) {
        std::cerr << "Error: " << e.what() << "\n";
        return EXIT_ERROR;
    }
    return 0;
}
