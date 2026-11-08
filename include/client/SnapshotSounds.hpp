/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11
** File description:
** SnapshotSounds
*/


#pragma once

#include "client/Audio.hpp"
#include "client/client.hpp"

// sound: the server sends no event, so we compare the new snapshot with the previous one
void playSnapshotSounds(Audio &audio, const Snapshot &before, const Snapshot &after);
