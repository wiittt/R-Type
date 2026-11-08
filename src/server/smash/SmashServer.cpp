/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** SmashServer
*/

#include "server/smash/SmashServer.hpp"
#include "engine/ecs/systems.hpp"
#include "engine/physics/physics_config.hpp"
#include "game/game_systems.hpp"
#include "engine/ecs/timer.hpp"

game_rules SmashServer::s_rules{}; // NOLINT(cppcoreguidelines-avoid-non-const-global-variables): written by main only
items_config SmashServer::s_items{}; // NOLINT(cppcoreguidelines-avoid-non-const-global-variables): written by main only

// The rules loader only accepts known arenas: the first one is only a safety net
static const arena_layout &arenaNamed(const std::string &name)
{
    const arena_layout *arena = find_arena(name);

    return arena != nullptr ? *arena : ARENAS.front();
}

SmashServer::SmashServer(engine::net::PacketsQueue<engine::net::Packet> &roomQueue, engine::net::NetworkServer &network)
    : _roomQueue(roomQueue), _network(network), _rules(s_rules), _arena(arenaNamed(_rules.arena)),
      _items(s_items, item_area{_arena.stage.pos.x, _arena.stage.pos.x + _arena.stage.size.x, ITEM_SPAWN_Y},
          std::random_device{}())
{
    physics_config physics;

    physics.gravity = _rules.gravity;
    _registry.set_resource<physics_config>(physics); // before the systems: they keep it
    register_components(_registry);
    register_physics_systems(_registry);
    spawnStage();
}

void SmashServer::setRules(const game_rules &rules)
{
    s_rules = rules;
}

void SmashServer::setItems(const items_config &items)
{
    s_items = items;
}

// Game loop

void SmashServer::run()
{
    fixed_timestep timer; // 60 ticks per second

    while (_running) {
        handlePackets();
        int steps = timer.advance();
        if (steps > 0) {
            float dt = static_cast<float>(timer.dt());

            float elapsed = 0.F;

            applyInputs();
            for (int step = 0; step < steps; ++step) {
                rememberLives();
                _registry.run_systems(dt);
                float played = _registry.dt(); // 0 during a hitstop (registry::freeze): the timers wait too

                applyKnockOuts();
                updateCombat(played);
                updateRocks(played);
                updateItems(played);
                elapsed += played;
            }
            updateMatch(elapsed);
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
