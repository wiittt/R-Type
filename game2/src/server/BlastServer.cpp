/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** BlastServer
*/

#include "blastgrid/BlastServer.hpp"
#include "blastgrid/Systems.hpp"
#include "engine/ecs/timer.hpp"

namespace blastgrid {

std::vector<arena> BlastServer::s_arenas;

BlastServer::BlastServer(engine::net::PacketsQueue<engine::net::Packet> &roomQueue,
    engine::net::NetworkServer &network)
    : _roomQueue(roomQueue), _network(network), _arenas(s_arenas)
{
    register_components(_registry);
    register_systems(_registry);
    buildArena(0, false);
}

void BlastServer::setArenas(const std::vector<arena> &arenas)
{
    s_arenas = arenas;
}

void BlastServer::run()
{
    fixed_timestep timer;

    while (_running) {
        handlePackets();
        int steps = timer.advance();
        if (steps > 0) {
            float dt = static_cast<float>(timer.dt());

            for (int step = 0; step < steps && worldRuns(); ++step) {
                applyInputs();
                _registry.run_systems(dt);
                resolveExplosions();
                handlePickups();
                handleDeaths();
            }
            updateMatch(dt * static_cast<float>(steps));
            sendSnapshot();
        }
        _network.sendPendingPackets();
        timer.sleep();
    }
}

void BlastServer::stop()
{
    _running = false;
}

blastPacket::Phase BlastServer::getPhase() const
{
    return _phase;
}

}
