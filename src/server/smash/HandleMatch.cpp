/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** HandleMatch
*/

#include <algorithm>
#include <cmath>
#include <iostream>
#include <optional>
#include "server/smash/SmashServer.hpp"
#include "components/components.hpp"

// Match rules (game_rules, docs/Server/Rules.md):
// WAITING -> COUNTDOWN -> FIGHTING -> MATCH_OVER -> WAITING
// Lives mode: the match ends when one player has lives left. Timer mode: when the time is up.

void SmashServer::updateMatch(float elapsed)
{
    switch (_phase.load()) {
        case smashPacket::MatchPhase::WAITING:
            if (everyoneReady())
                startCountdown();
            break;
        case smashPacket::MatchPhase::COUNTDOWN:
            _phaseTimer -= elapsed;
            if (_players.size() < MIN_PLAYERS)
                _phase = smashPacket::MatchPhase::WAITING; // someone left: the others stay ready
            else if (_phaseTimer <= 0.F)
                startFight();
            break;
        case smashPacket::MatchPhase::FIGHTING:
            if (_rules.end == match_end::TIMER)
                _phaseTimer -= elapsed;
            if (isMatchOver())
                endMatch();
            break;
        case smashPacket::MatchPhase::MATCH_OVER:
            _phaseTimer -= elapsed;
            if (_phaseTimer <= 0.F)
                backToWaiting();
            break;
        case smashPacket::MatchPhase::ROUND_OVER:
            break; // one round per match for now
    }
}

bool SmashServer::everyoneReady() const
{
    if (_players.size() < MIN_PLAYERS)
        return false;
    return std::all_of(_players.begin(), _players.end(),
        [](const auto &entry) { return entry.second.ready; });
}

// Everybody back on its spawn point with its lives, without control for COUNTDOWN_TIME
void SmashServer::startCountdown()
{
    resetPlayers();
    _round = 1;
    _winner = smashPacket::NO_SLOT;
    _phaseTimer = COUNTDOWN_TIME;
    _phase = smashPacket::MatchPhase::COUNTDOWN;
    if (_rules.end == match_end::LIVES)
        std::cout << "Match starts: " << _rules.lives << " lives each\n";
    else
        std::cout << "Match starts: " << _rules.time_limit << " s, best KOs - falls wins\n";
}

void SmashServer::startFight()
{
    _phaseTimer = _rules.time_limit; // only counts down in timer mode
    _rockTimer = ROCK_INTERVAL;
    _phase = smashPacket::MatchPhase::FIGHTING;
}

bool SmashServer::isMatchOver() const
{
    if (_players.size() < MIN_PLAYERS)
        return true; // the others left: the last one wins
    if (_rules.end == match_end::TIMER)
        return _phaseTimer <= 0.F;
    auto inArena = std::count_if(_players.begin(), _players.end(),
        [](const auto &entry) { return !entry.second.eliminated; });
    return inArena <= 1;
}

void SmashServer::endMatch()
{
    _winner = findWinner();
    removeRocks();
    _phaseTimer = RESULTS_TIME;
    _phase = smashPacket::MatchPhase::MATCH_OVER;
    if (_winner == smashPacket::NO_SLOT)
        std::cout << "Match over: draw\n";
    else
        std::cout << "Match over: player " << _winner + 1 << " wins\n";
}

// Players have to send PLAYER_READY again for the next match
void SmashServer::backToWaiting()
{
    resetPlayers();
    for (auto &entry : _players)
        entry.second.ready = false;
    _round = 0;
    _winner = smashPacket::NO_SLOT;
    _phaseTimer = 0.F;
    _phase = smashPacket::MatchPhase::WAITING;
}

void SmashServer::resetPlayers()
{
    auto &lives = _registry.get_components<component::lives>();

    for (auto &entry : _players) {
        Player &player = entry.second;

        removeProjectiles(player.entity);
        placeAtSpawn(player);
        player.eliminated = false;
        player.kos = 0;
        player.falls = 0;
        lives[player.entity]->lives = startLives();
    }
}

// Lives mode: one life less, out of the arena at 0. Timer mode: one fall more and one KO for the last
// player who hit it. A fall outside FIGHTING costs nothing.
void SmashServer::onFall(Player &player)
{
    if (_phase == smashPacket::MatchPhase::FIGHTING && _rules.end == match_end::LIVES) {
        int &lives = _registry.get_components<component::lives>()[player.entity]->lives;

        lives = std::max(0, lives - 1);
        if (lives == 0) {
            player.eliminated = true;
            removeFromArena(player);
            std::cout << "Player " << player.slot + 1 << " is out of lives\n";
            return;
        }
    } else if (_phase == smashPacket::MatchPhase::FIGHTING) {
        player.falls += 1;
        for (auto &entry : _players) {
            if (entry.second.slot == player.lastHitBy && &entry.second != &player)
                entry.second.kos += 1;
        }
    }
    placeAtSpawn(player);
}

// Lives mode: the last player in the arena. Timer mode: the best KOs - falls. A tie is a draw.
uint8_t SmashServer::findWinner() const
{
    std::optional<int> best;
    uint8_t winner = smashPacket::NO_SLOT;

    for (const auto &entry : _players) {
        const Player &player = entry.second;
        int score = player.kos - player.falls; // always 0 in lives mode

        if (player.eliminated)
            continue;
        if (!best || score > *best) {
            best = score;
            winner = player.slot;
        } else if (score == *best) {
            winner = smashPacket::NO_SLOT;
        }
    }
    return winner;
}

// Timer mode: unlimited lives, sent as 0 so the HUD shows none
int SmashServer::startLives() const
{
    return _rules.end == match_end::LIVES ? _rules.lives : 0;
}

// No control during the countdown, on the results screen, or once out of lives
bool SmashServer::canPlay(const Player &player) const
{
    smashPacket::MatchPhase phase = _phase;

    return !player.eliminated
        && (phase == smashPacket::MatchPhase::WAITING || phase == smashPacket::MatchPhase::FIGHTING);
}

// Whole seconds, rounded up: 3, 2, 1 in COUNTDOWN, then the time limit in timer mode
uint16_t SmashServer::timeLeft() const
{
    smashPacket::MatchPhase phase = _phase;
    bool counting = phase == smashPacket::MatchPhase::COUNTDOWN
        || (phase == smashPacket::MatchPhase::FIGHTING && _rules.end == match_end::TIMER);

    if (!counting)
        return smashPacket::NO_TIMER;
    return static_cast<uint16_t>(std::ceil(std::max(_phaseTimer, 0.F)));
}
