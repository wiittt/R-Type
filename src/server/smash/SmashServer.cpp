/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** SmashServer
*/

#include "server/smash/SmashServer.hpp"
#include <algorithm>
#include <iostream>
#include <vector>
#include "engine/ecs/timer.hpp"

SmashServer::SmashServer(PacketsQueue<smashPacket::Packet> &packetsQueue, NetworkServer &network)
    : _packetsQueue(packetsQueue), _network(network)
{
}

// Game loop

void SmashServer::run()
{
    fixed_timestep timer; // 60 ticks per second

    while (_running) {
        handlePackets();
        checkTimeouts();
        int steps = timer.advance();
        // The game logic will run here, `steps` times, with timer.dt() as delta time
        if (steps > 0) {
            sendSnapshot();
        }
        _network.sendPendingPackets();
        timer.sleep();
    }
}

void SmashServer::stop()
{
    _running = false;
}
