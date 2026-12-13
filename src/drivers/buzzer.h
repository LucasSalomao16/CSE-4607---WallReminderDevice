#pragma once
#include "pico/stdlib.h"
void buzzerInit(uint pin, uint freqHz);

// true = tone at the init frequency, false = silent
void buzzerSet(bool on);

// Plays freqHz (about 40 Hz and up), or silence when freqHz == 0. Used by melody.cpp.
void buzzerTone(uint freqHz);