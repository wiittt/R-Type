/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Screens
*/

#include "client/Screens.hpp"
#include <string>
#include "client/Colors.hpp"

void drawPlayersHud(sf::RenderWindow &window, const Hud &hud, const Snapshot &snapshot,
    const std::vector<std::optional<sf::Texture>> &itemTextures, bool colorblind)
{
    std::vector<PlayerHudInfo> hudPlayers;

    for (const PlayerInfo &player : snapshot.players) {
        PlayerHudInfo info;
        info.name = playerName(player.slot);
        info.percent = player.damage;
        info.lives = player.lives;
        info.color = slotColor(player.slot, colorblind);
        // heldItem is an index in config/items.json
        if (player.heldItem != smashPacket::NO_ITEM && player.heldItem < itemTextures.size()
            && itemTextures[player.heldItem])
            info.heldItem = &*itemTextures[player.heldItem];
        hudPlayers.push_back(info);
    }
    hud.draw(window, hudPlayers);
}

static void drawWaiting(sf::RenderWindow &window, const Hud &hud, const Snapshot &snapshot)
{
    // size of the HUD view, not of the window
    sf::Vector2f size = window.getView().getSize();
    std::size_t count = snapshot.players.size();
    std::string title = "Waiting for players... (" + std::to_string(count) + "/"
        + std::to_string(ROOM_MIN_PLAYERS) + ")";

    if (count >= static_cast<std::size_t>(ROOM_MIN_PLAYERS))
        title = "Get ready!";
    // no dark layer so the players still see the arena
    hud.drawCenteredText(window, title, 48, sf::Color::White, {size.x / 2.f, size.y / 2.f - 40.f});
    hud.drawCenteredText(window, "P: settings   Escape: quit", 24, sf::Color(180, 180, 180),
        {size.x / 2.f, size.y / 2.f + 20.f});
}

void drawPhase(sf::RenderWindow &window, const Hud &hud, const Snapshot &snapshot, bool colorblind)
{
    bool hasTimer = snapshot.timeLeft != smashPacket::NO_TIMER;
    std::string subtitle = "Next match in a few seconds (Escape to quit)";

    if (snapshot.phase == MatchPhase::WAITING)
        drawWaiting(window, hud, snapshot);
    if (snapshot.phase == MatchPhase::COUNTDOWN && hasTimer)
        hud.drawCountdown(window, snapshot.timeLeft);
    if (snapshot.phase == MatchPhase::FIGHTING && hasTimer)
        hud.drawTimer(window, snapshot.timeLeft);
    if (snapshot.phase != MatchPhase::MATCH_OVER)
        return;
    if (snapshot.winner == smashPacket::NO_SLOT)
        hud.drawMessage(window, "Draw!", subtitle, sf::Color::White);
    else
        hud.drawMessage(window, playerName(snapshot.winner) + " wins!", subtitle,
            slotColor(snapshot.winner, colorblind));
}

void drawPlayerLeft(sf::RenderWindow &window, const Hud &hud, uint8_t slot, bool colorblind)
{
    sf::Vector2f size = window.getView().getSize();

    hud.drawCenteredText(window, playerName(slot) + " left the game", 28, slotColor(slot, colorblind),
        {size.x / 2.f, size.y - 100.f});
}