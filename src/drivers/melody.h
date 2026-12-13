#pragma once
#include <cstdint>

// Non-blocking song player on top of the buzzer. Nothing here waits:
// melodyUpdate() is called every main-loop pass and switches notes when
// the current one's time is up.

void melodyStart(int song, bool loop, uint32_t nowMs);  // restarts if already playing
void melodyStop();
void melodyUpdate(uint32_t nowMs);
bool melodyPlaying();
