#pragma once
#include <cstdint>

// One note
struct Note {
    uint16_t freq;
    uint16_t ms;
};

struct Song {
    const char* name;      // shown on the phone
    const Note* notes;
    int count;
    bool accelerate;       // each repeat plays a bit faster (Mountain King)
};

// All songs the buzzer can play. Index 0 is the classic beep.
// To add a song: write its notes in songs.cpp and add a line to SONGS there.
extern const Song SONGS[];
extern const int SONG_COUNT;

constexpr int DEFAULT_SONG = 1;   // Westminster chimes
