#include "songs.h"

// Note frequencies in Hz. Everything is pitched 1-2 octaves above the
// original tunes: a small passive buzzer is quiet and buzzy below ~800 Hz
// and loudest near its resonance (~2.7 kHz).
enum : uint16_t {
    R   = 0,                                    // rest
    C5  = 523,  E5  = 659,  G_5 = 831,  A5  = 880,  B5  = 988,   // G_5 = G#5
    C6  = 1047, Cs6 = 1109, D6  = 1175, Ds6 = 1245, E6  = 1319,
    F6  = 1397, Fs6 = 1480, G6  = 1568, Gs6 = 1661, A6  = 1760, B6 = 1976,
    BEEP = 2700,                                // the buzzer's loudest pitch
};

// ---- 0. Classic beep: the original alarm, as two short beeps.
static const Note classic[] = {
    {BEEP, 150}, {R, 100}, {BEEP, 150}, {R, 600},
};

// ---- 1. Westminster chimes (the four "quarters" of the hour chime).
static const Note westminster[] = {
    {Gs6, 450}, {Fs6, 450}, {E6, 450}, {B5, 900}, {R, 150},
    {E6, 450},  {Gs6, 450}, {Fs6, 450}, {B5, 900}, {R, 150},
    {E6, 450},  {Fs6, 450}, {Gs6, 450}, {E6, 900}, {R, 150},
    {Gs6, 450}, {E6, 450},  {Fs6, 450}, {B5, 900},
};

// ---- 2. Fur Elise (Beethoven), opening theme. Sixteenth note = 160 ms.
static const Note furElise[] = {
    {E6, 160}, {Ds6, 160}, {E6, 160}, {Ds6, 160}, {E6, 160}, {B5, 160}, {D6, 160}, {C6, 160},
    {A5, 480}, {R, 160}, {C5, 160}, {E5, 160}, {A5, 160},
    {B5, 480}, {R, 160}, {E5, 160}, {G_5, 160}, {B5, 160},
    {C6, 480}, {R, 160}, {E5, 160},
    {E6, 160}, {Ds6, 160}, {E6, 160}, {Ds6, 160}, {E6, 160}, {B5, 160}, {D6, 160}, {C6, 160},
    {A5, 480}, {R, 160}, {C5, 160}, {E5, 160}, {A5, 160},
    {B5, 480}, {R, 160}, {E5, 160}, {C6, 160}, {B5, 160},
    {A5, 800},
};

// ---- 3. Ode to Joy (Beethoven, 9th symphony). Quarter note = 300 ms.
static const Note odeToJoy[] = {
    {E6, 300}, {E6, 300}, {F6, 300}, {G6, 300}, {G6, 300}, {F6, 300}, {E6, 300}, {D6, 300},
    {C6, 300}, {C6, 300}, {D6, 300}, {E6, 300}, {E6, 450}, {D6, 150}, {D6, 600},
    {E6, 300}, {E6, 300}, {F6, 300}, {G6, 300}, {G6, 300}, {F6, 300}, {E6, 300}, {D6, 300},
    {C6, 300}, {C6, 300}, {D6, 300}, {E6, 300}, {D6, 450}, {C6, 150}, {C6, 600},
};

// ---- 4. In the Hall of the Mountain King (Grieg). Eighth note = 200 ms.
// accelerate = true: every repeat gets faster, like the real piece.
static const Note mountainKing[] = {
    {B5, 200}, {Cs6, 200}, {D6, 200}, {E6, 200}, {Fs6, 200}, {D6, 200}, {Fs6, 400},
    {F6, 200}, {Cs6, 200}, {F6, 400},
    {E6, 200}, {C6, 200},  {E6, 400},
    {B5, 200}, {Cs6, 200}, {D6, 200}, {E6, 200}, {Fs6, 200}, {D6, 200}, {Fs6, 200}, {B6, 200},
    {A6, 200}, {Fs6, 200}, {D6, 200}, {Fs6, 200}, {A6, 800},
};

#define SONG(name, notes, accel) { name, notes, sizeof(notes) / sizeof(notes[0]), accel }

const Song SONGS[] = {
    SONG("Classic beep",       classic,      false),
    SONG("Westminster chimes", westminster,  false),
    SONG("F\xC3\xBCr Elise",   furElise,     false),   // "Für" as UTF-8
    SONG("Ode to Joy",         odeToJoy,     false),
    SONG("Mountain King",      mountainKing, true),
};
const int SONG_COUNT = sizeof(SONGS) / sizeof(SONGS[0]);
