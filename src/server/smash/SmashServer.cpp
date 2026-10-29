/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** SmashServer
*/

#include "server/smash/SmashServer.hpp"
#include "engine/ecs/systems.hpp"
#include "engine/ecs/timer.hpp"

SmashServer::SmashServer(PacketsQueue<smashPacket::Packet> &roomQueue, PacketsQueue<smashPacket::Packet> &networkQueue,
    NetworkServer &network)
    : _roomQueue(roomQueue), _networkQueue(networkQueue), _network(network)
{
    register_components(_registry);
    register_physics_systems(_registry);
    spawnStage();
}

// Game loop

void SmashServer::run()
{
    fixed_timestep timer; // 60 ticks per second

    while (_running) {
        handlePackets();
        checkTimeouts();
        int steps = timer.advance();
        if (steps > 0) {
            applyInputs();
            for (int step = 0; step < steps; ++step) {
                _registry.run_systems(static_cast<float>(timer.dt()));
                updateCombat(static_cast<float>(timer.dt()));
            }
            respawnFallenPlayers();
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

smashPacket::MatchPhase SmashServer::getPhase() const
{
    return _phase;
}
