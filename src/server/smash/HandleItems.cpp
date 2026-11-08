/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** HandleItems
*/

#include "server/smash/SmashServer.hpp"
#include "components/components.hpp"

// Items (docs/Engine/Items.md): the game layer moves them, picks them up and makes the bombs explode.
// The server decides when they appear and hits the players caught in an explosion.

// After the systems: new items only while FIGHTING, then the explosions of this tick
void SmashServer::updateItems(float dt)
{
    if (_phase == smashPacket::MatchPhase::FIGHTING)
        _items.update(_registry, dt);
    for (const explosion_hit &hit : take_explosions(_registry)) {
        for (auto &entry : _players) {
            if (entry.second.entity == hit.victim)
                hitPlayer(entry.second, hit.box, hit.toward_left, slotOf(hit.owner));
        }
    }
}

// A KO or a new match: the player loses the item it holds and its boosts
void SmashServer::loseItems(Player &player)
{
    entity_t character = registry::entity_from_index(player.entity);

    _registry.remove_component<component::held_item>(character);
    _registry.remove_component<component::boost>(character);
}
