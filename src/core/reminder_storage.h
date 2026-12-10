#pragma once

#include "reminderqueue.h"

bool saveReminders(const ReminderQueue& queue);
bool loadReminders(ReminderQueue& queue);