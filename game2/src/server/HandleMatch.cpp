/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** HandleMatch
*/

#include <algorithm>
#include <cmath>
#include <iostream>
#include "blastgrid/BlastServer.hpp"

namespace blastgrid {

using blastPacket::Phase;

void BlastServer::updateMatch(float elapsed)
{
    switch (_phase.load()) {
        case Phase::WAITING:
            if (everyoneReady()) {
                _round = 0;
                for (auto &entry : _players)
                    entry.second.wins = 0;
                startRound();
            }
            break;
        case Phase::COUNTDOWN:
            _phaseTimer -= elapsed;
            if (_players.size() < MIN_PLAYERS)
                backToWaiting();
            else if (_phaseTimer <= 0.F)
                _phase = Phase::PLAYING;
            break;
        case Phase::PLAYING:
            if (aliveCount() <= 1)
                endRound();
            break;
        case Phase::ROUND_OVER:
            _phaseTimer -= elapsed;
            if (_phaseTimer > 0.F)
                break;
            if (_players.size() < MIN_PLAYERS || std::any_of(_players.begin(), _players.end(),
                    [](const auto &entry) { return entry.second.wins >= WINS_TO_MATCH; }))
                endMatch();
            else
                startRound();
            break;
        case Phase::MATCH_OVER:
            _phaseTimer -= elapsed;
            if (_phaseTimer <= 0.F)
                backToWaiting();
            break;
    }
}

bool BlastServer::everyoneReady() const
{
    if (_players.size() < MIN_PLAYERS)
        return false;
    return std::all_of(_players.begin(), _players.end(),
        [](const auto &entry) { return entry.second.ready; });
}

void BlastServer::startRound()
{
    ++_round;
    buildArena((_round - 1U) % _arenas.size(), true);
    clearBombsAndFlames();
    for (auto &entry : _players) {
        resetPlayer(entry.second);
        placeAtSpawn(entry.second);
    }
    _winner = blastPacket::NO_SLOT;
    _phaseTimer = COUNTDOWN_TIME;
    _phase = Phase::COUNTDOWN;
    std::cout << "Round " << static_cast<int>(_round) << " on " << _arenas.at(_arenaIndex).name << "\n";
}

void BlastServer::endRound()
{
    _winner = blastPacket::NO_SLOT;
    for (auto &entry : _players) {
        if (entry.second.alive) {
            _winner = entry.second.slot;
            ++entry.second.wins;
        }
    }
    _phaseTimer = ROUND_OVER_TIME;
    _phase = Phase::ROUND_OVER;
    if (_winner == blastPacket::NO_SLOT)
        std::cout << "Round " << static_cast<int>(_round) << ": draw\n";
    else
        std::cout << "Round " << static_cast<int>(_round) << ": player " << _winner + 1 << " wins\n";
}

void BlastServer::endMatch()
{
    uint8_t best = 0;

    _winner = blastPacket::NO_SLOT;
    for (const auto &entry : _players) {
        if (entry.second.wins > best) {
            best = entry.second.wins;
            _winner = entry.second.slot;
        } else if (entry.second.wins == best) {
            _winner = blastPacket::NO_SLOT;
        }
    }
    _phaseTimer = MATCH_OVER_TIME;
    _phase = Phase::MATCH_OVER;
    if (_winner == blastPacket::NO_SLOT)
        std::cout << "Match over: draw\n";
    else
        std::cout << "Match over: player " << _winner + 1 << " wins\n";
}

void BlastServer::backToWaiting()
{
    buildArena(0, false);
    clearBombsAndFlames();
    for (auto &entry : _players) {
        Player &player = entry.second;

        resetPlayer(player);
        player.wins = 0;
        player.ready = false;
        placeAtSpawn(player);
    }
    _round = 0;
    _winner = blastPacket::NO_SLOT;
    _phaseTimer = 0.F;
    _phase = Phase::WAITING;
}

void BlastServer::resetPlayer(Player &player)
{
    player.alive = true;
    player.bombHeld = false;
    player.bombs = START_BOMBS;
    player.range = START_RANGE;
    player.speed = START_SPEED;
    player.facing = blastPacket::Direction::DOWN;
}

std::size_t BlastServer::aliveCount() const
{
    return static_cast<std::size_t>(std::count_if(_players.begin(), _players.end(),
        [](const auto &entry) { return entry.second.alive; }));
}

bool BlastServer::worldRuns() const
{
    Phase phase = _phase;

    return phase == Phase::WAITING || phase == Phase::PLAYING;
}

uint16_t BlastServer::timeLeft() const
{
    Phase phase = _phase;

    if (phase == Phase::COUNTDOWN || phase == Phase::ROUND_OVER || phase == Phase::MATCH_OVER)
        return static_cast<uint16_t>(std::ceil(std::max(0.F, _phaseTimer)));
    return blastPacket::NO_TIMER;
}

}
