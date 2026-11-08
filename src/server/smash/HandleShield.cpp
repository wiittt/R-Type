/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** HandleShield
*/

#include "server/smash/SmashServer.hpp"
#include "components/components.hpp"

// Shield: held on the ground, the character stands still, cannot attack and every hit is blocked.
// Not moving is done by input_system and drop_input_system (SHIELD state), the blocked hit by hitPlayer.

// SHIELD while the button is held on the ground. It only starts from IDLE: it never cancels an attack
// or a hitstun. Released, or no longer on the ground: back to IDLE.
void SmashServer::updateShield(Player &player, bool shieldHeld)
{
    component::state &status = *_registry.get_components<component::state>()[player.entity];
    bool grounded = _registry.get_components<component::grounded>()[player.entity]->on_ground;

    if (status.current == component::player_state::SHIELD && (!shieldHeld || !grounded))
        status.current = component::player_state::IDLE;
    else if (status.current == component::player_state::IDLE && shieldHeld && grounded)
        status.current = component::player_state::SHIELD;
}

bool SmashServer::isShielding(const Player &player) const
{
    return _registry.get_components<component::state>()[player.entity]->current == component::player_state::SHIELD;
}
