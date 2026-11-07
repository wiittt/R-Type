/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Audio
*/

#include "client/Audio.hpp"
#include <filesystem>

void Audio::load(const std::string &folder)
{
    // file of each sound effect
    const std::map<SoundEffect, std::string> files = {
        {SoundEffect::JUMP, "jump.ogg"},
        {SoundEffect::ATTACK, "attack.ogg"},
        {SoundEffect::HIT, "hit.ogg"},
        {SoundEffect::KO, "ko.ogg"},
    };

    // a missing file is skipped before SFML tries to open it, so it prints no error
    for (const auto &[effect, name] : files) {
        std::string path = folder + "/" + name;
        sf::SoundBuffer buffer;

        if (std::filesystem::exists(path) && buffer.loadFromFile(path))
            _buffers.emplace(effect, std::move(buffer));
    }

    std::string musicPath = folder + "/music.ogg";
    _hasMusic = std::filesystem::exists(musicPath) && _music.openFromFile(musicPath);
    if (_hasMusic)
        _music.setLooping(true);
}

void Audio::playMusic()
{
    if (_hasMusic)
        _music.play();
}

void Audio::play(SoundEffect effect)
{
    auto it = _buffers.find(effect);
    if (it == _buffers.end())
        return;

    // forget the sounds that are over
    _sounds.remove_if([](const sf::Sound &sound) {
        return sound.getStatus() == sf::Sound::Status::Stopped;
    });
    sf::Sound &sound = _sounds.emplace_back(it->second);
    sound.setVolume(_effectsVolume);
    sound.play();
}

void Audio::setVolumes(float music, float effects)
{
    if (_hasMusic)
        _music.setVolume(music);
    _effectsVolume = effects;
    for (sf::Sound &sound : _sounds)
        sound.setVolume(effects);
}