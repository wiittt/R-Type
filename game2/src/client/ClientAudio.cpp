/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** ClientAudio
*/

#include <algorithm>
#include <filesystem>
#include "blastgrid/client/BlastClient.hpp"

namespace blastgrid {

using blastPacket::EntityInfo;
using blastPacket::EntityType;
using blastPacket::Snapshot;

namespace {

constexpr const char *SOUNDS_FOLDER = "assets/sounds/";

std::size_t bombCount(const Snapshot &snapshot)
{
    return static_cast<std::size_t>(std::count_if(snapshot.entities.begin(), snapshot.entities.end(),
        [](const EntityInfo &entity) { return entity.type == EntityType::BOMB; }));
}

std::size_t flameCount(const Snapshot &snapshot)
{
    return static_cast<std::size_t>(std::count_if(snapshot.tiles.begin(), snapshot.tiles.end(),
        [](uint8_t tile) { return (tile & blastPacket::FLAME_FLAG) != 0; }));
}

}

void BlastClient::loadSounds()
{
    const std::map<std::string, std::string> files = {
        {"place", "attack.ogg"},
        {"blast", "hit.ogg"},
        {"out", "ko.ogg"},
        {"power", "jump.ogg"},
    };

    for (const auto &[event, file] : files) {
        std::string path = std::string(SOUNDS_FOLDER) + file;
        sf::SoundBuffer buffer;

        if (std::filesystem::exists(path) && buffer.loadFromFile(path))
            _soundBuffers.emplace(event, std::move(buffer));
    }
    std::string music = std::string(SOUNDS_FOLDER) + "music.ogg";

    _hasMusic = std::filesystem::exists(music) && _music.openFromFile(music);
    if (!_hasMusic)
        return;
    _music.setLooping(true);
    _music.setVolume(MUSIC_VOLUME);
    _music.play();
}

void BlastClient::playSound(const std::string &event)
{
    auto found = _soundBuffers.find(event);

    if (found == _soundBuffers.end())
        return;
    _sounds.remove_if([](const sf::Sound &sound) { return sound.getStatus() == sf::Sound::Status::Stopped; });
    _sounds.emplace_back(found->second).play();
}

void BlastClient::playEvents(const Snapshot &previous, const Snapshot &next)
{
    bool sameRound = previous.round == next.round;

    if (sameRound && bombCount(next) > bombCount(previous))
        playSound("place");
    if (flameCount(next) > flameCount(previous))
        playSound("blast");
    for (const blastPacket::PlayerInfo &player : next.players) {
        for (const blastPacket::PlayerInfo &before : previous.players) {
            if (before.slot != player.slot)
                continue;
            if (before.alive != 0 && player.alive == 0)
                playSound("out");
            bool stronger = player.bombs > before.bombs || player.range > before.range || player.speed > before.speed;

            if (sameRound && stronger)
                playSound("power");
        }
    }
}

}
