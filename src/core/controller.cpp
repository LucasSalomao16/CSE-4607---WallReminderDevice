#include "controller.h"
#include <cstdio>

Output Controller::eventOccur(Event event, unsigned int time) {
    nowSec = time / 1000;

    switch (currentState) {
        case State::idle:
            if (queue.peekDue(nowSec)) {
                currentState = State::armed;
            }
            break;

        case State::armed:
            // Reminder deleted from the phone? Check this FIRST, before motion.
            if (!queue.peekDue(nowSec)) {
                currentState = State::idle;
            }
            else if (event == Event::motion) {
                currentState = State::alerting;
                alarmStart = time;
                const Reminder* r = queue.peekDue(nowSec);
                printf("ALERTING: #%lu \"%s\"\n", (unsigned long)r->id, r->text);
            }
            break;

        case State::alerting:
            if (!queue.peekDue(nowSec)) {               // NEW: deleted while ringing -> stop
                currentState = State::idle;
            }
            else if (event == Event::done) {
                finishReminder();
            }
            else if (event == Event::snooze) {
                currentState = State::snoozed;
                snoozeStart = time;
            }
            else if (event == Event::tick && time - alarmStart >= ALARM_TIMEOUT_MS) {
                currentState = State::armed;
            }
            break;

        case State::snoozed:
            if (!queue.peekDue(nowSec)) {               // NEW: deleted while snoozed -> stop
                currentState = State::idle;
            }
            else if (event == Event::done) {
                finishReminder();
            }
            else if (event == Event::tick && time - snoozeStart >= SNOOZE_MS) {
                currentState = State::alerting;
                alarmStart = time;
            }
            break;
    }

    return getOutputs();                                // CHANGED: one output table, not two
}

Output Controller::getOutputs() const {
    Output out;
    switch (currentState) {
        case State::idle:     out = {false, false, true};  break;
        case State::armed:    out = {false, false, true};  break;
        case State::alerting: out = {true,  true,  false}; break;
        case State::snoozed:  out = {false, false, true};  break;
    }
    return out;
}

void Controller::finishReminder() {
    if (queue.size() > 0) {
        const Reminder& r = queue.at(0);
        printf("Reminder #%lu \"%s\" done\n", (unsigned long)r.id, r.text);
    }

    queue.completeFront(nowSec);                        // CHANGED: no save here, main.cpp does it
    printf("Queue size now = %d\n", queue.size());

    if (queue.peekDue(nowSec)) {
        currentState = State::armed;
    } else {
        currentState = State::idle;
    }
}