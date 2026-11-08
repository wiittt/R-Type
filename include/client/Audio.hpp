/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** Audio
*/

#pragma once

#include <SFML/Audio.hpp>
#include <list>
#include <map>
#include <string>

// folder of the music and the sound effects
inline constexpr const char *SOUNDS_FOLDER = "assets/sounds";

// the short sounds of the game
enum class SoundEffect {
    JUMP,
    ATTACK,
    HIT,
    KO
};

// the music and the sound effects of the client
// a missing file is not an error: that sound is just not played
class Audio {
public:
    // load every sound found in the folder
    void load(const std::string &folder);

    // start the music, in a loop
    void playMusic();

    // play one sound effect, several can be heard at the same time
    void play(SoundEffect effect);

    // volumes from 0 to 100, applied right away
    void setVolumes(float music, float effects);

private:
    sf::Music _music;
    bool _hasMusic = false;
    std::map<SoundEffect, sf::SoundBuffer> _buffers;
    // the effects being played, a list so they never move in memory
    std::list<sf::Sound> _sounds;
    float _effectsVolume = 100.f;
};