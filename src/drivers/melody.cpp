#include "melody.h"
#include "buzzer.h"
#include "audio/songs.h"

constexpr uint32_t GAP_MS = 25;          // silence at the end of each note, so repeated notes sound separate
constexpr uint32_t LOOP_PAUSE_MS = 1200; // silence between repeats
constexpr int MIN_SPEED = 55;            // accelerating songs stop at 55% of the written length

static const Song* song = nullptr;  // nullptr = not playing
static bool looping = false;
static int noteIdx = 0;             // current note; == count means "pause before repeating"
static uint32_t noteStart = 0;
static int speedPct = 100;          // note length scale, lowered by accelerate
static bool gapOn = false;          // already silenced the end of this note

// How long the current note (or the loop pause) lasts, in ms.
static uint32_t currentLength() {
    if (noteIdx >= song->count) return LOOP_PAUSE_MS;
    return song->notes[noteIdx].ms * speedPct / 100;
}

static void beginNote(uint32_t nowMs) {
    noteStart = nowMs;
    gapOn = false;
    buzzerTone(noteIdx < song->count ? song->notes[noteIdx].freq : 0);
}

void melodyStart(int s, bool loop, uint32_t nowMs) {
    if (s < 0 || s >= SONG_COUNT) s = 0;
    song = &SONGS[s];
    looping = loop;
    noteIdx = 0;
    speedPct = 100;
    beginNote(nowMs);
}

void melodyStop() {
    song = nullptr;
    buzzerTone(0);
}

bool melodyPlaying() { return song != nullptr; }

void melodyUpdate(uint32_t nowMs) {
    if (song == nullptr) return;
    uint32_t elapsed = nowMs - noteStart;   // wrap-safe
    uint32_t len = currentLength();

    // Short silence at the end of each note.
    if (!gapOn && len > 2 * GAP_MS && elapsed >= len - GAP_MS) {
        buzzerTone(0);
        gapOn = true;
    }
    if (elapsed < len) return;

    // Next note, or end of the song.
    noteIdx++;
    if (noteIdx > song->count) {             // the loop pause just ended
        noteIdx = 0;
        if (song->accelerate && speedPct > MIN_SPEED) speedPct -= 12;
    }
   
    if (noteIdx == song->count && !looping) { 
        melodyStop(); 
        return; 
    }
    
    beginNote(nowMs);
}
