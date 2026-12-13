#pragma once

#include "reminderqueue.h"

// Saves the queue and the alarm song index to the last flash sector.
// Slow (~50 ms, interrupts off): call from the main loop, never a network callback.
bool saveReminders(const ReminderQueue& queue, int song);

// Loads both back. song is only changed if the saved data has one.
bool loadReminders(ReminderQueue& queue, int& song);