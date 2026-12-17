#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include "pico/stdlib.h"
#include "core/controller.h"
#include "core/reminder_storage.h"
#include "drivers/buzzer.h"
#include "drivers/pir.h"
#include "drivers/button.h"
#include "net/httpparse.h"   // for HttpHandler

#include "display/canvas.h"
#include "display/hub75.h"
#include "display/text_layout.h"
#include "display/draw_text.h"

#include "net/api.h"
#include "net/netcore.h"
#include "sys/shared.h"
#include "drivers/melody.h"
#include "audio/songs.h"

// This file is CORE 0 (the device). Core 1 (the network) lives in
// net/netcore.cpp. See sys/shared.h for how the two share data.

// ----- pins (move to config.h later)
constexpr uint BUZZER_PIN = 14;     // GP14 = physical pin 19
constexpr uint SNOOZE_PIN = 17;     // GP17 = physical pin 22
constexpr uint DONE_PIN = 16;       // GP16 = physical pin 21
constexpr uint BUZZER_FREQ_HZ = 2700;
constexpr uint PIR_PIN = 15;        // GP15 = physical pin 20


// this runs on core 0
Controller ctrl;
static bool saveNeeded = false;              // queue or song changed: write flash
static int currentSong = DEFAULT_SONG;       // alarm song, set from the phone

// --------- helper functions BELOW

uint32_t nowMs() {
    return to_ms_since_boot(get_absolute_time());
}

const char* stateName(State s) {
    switch (s) {
        case State::idle:     return "IDLE";
        case State::armed:    return "ARMED";
        case State::alerting: return "ALERTING";
        case State::snoozed:  return "SNOOZED";
    }
    return "?";
}

State currentState() {
    ModelLock lock;
    return ctrl.getCurrentState();
}

int songNow() {
    ModelLock lock;
    return currentSong;
}

// Core 0 only (buzzer). The LED is on the Wi-Fi chip, so core 1 switches it.
void applyOutputs(const Output& out) {
    ledOn.store(out.alarmOn);
    // Only called on state changes, so this (re)starts the song when the
    // alarm begins and stops it when it ends. melodyUpdate() in the loop plays it.
    if (out.alarmOn) melodyStart(songNow(), true, nowMs());
    else             melodyStop();
}

void updateDisplay(const Hub75Pins& pins, Canvas& canvas) {
    char text[sizeof(Reminder::text)];
    bool show = false;
    {
        ModelLock lock;
        const Reminder* current = ctrl.getOutputs().displayTxt ? ctrl.currentReminder() : nullptr;
        if (current != nullptr) {
            memcpy(text, current->text, sizeof(text));
            show = true;
        }
    }

    canvas.clear(0);
    if (show) {
        TextLayout layout;
        layoutText(text, layout);
        drawLayoutCentered(canvas, layout, 0x00FFFFFF);
    }
    hub75_draw_canvas(pins, canvas);
}

void handle(Event e) {
    State before, after;
    Output out;
    {
        ModelLock lock;
        before = ctrl.getCurrentState();
        out = ctrl.eventOccur(e, nowMs());
        after = ctrl.getCurrentState();
        // Done removed (or rescheduled) a reminder -> persist the queue
        if (after != before && e == Event::done) saveNeeded = true;
    }
    // Hardware and printing happen outside the lock.
    if (after != before) {
        applyOutputs(out);
        printf("%s -> %s  [alarm=%d text=%d img=%d]\n",
               stateName(before), stateName(after),
               out.alarmOn, out.displayTxt, out.displayImg);
    }
}

// Writes the queue + song to flash if something changed. Copies them under the lock (microseconds), then writes the copy without it. 
void saveIfNeeded() {
    static ReminderQueue copy;   // static: 1.2 KB, keep it off the stack
    int song;
    {
        ModelLock lock;
        if (!saveNeeded) return;
        saveNeeded = false;
        copy = ctrl.queue;
        song = currentSong;
    }
    printf("Saving %d reminder(s) to flash...\n", copy.size());
    if (saveReminders(copy, song)) printf("Saved.\n");
}

// Runs one command that core 1 queued for us.
void runCommand(const Cmd& cmd) {
    switch (cmd.type) {
        case CmdType::done:
            printf("PHONE: done\n");
            handle(Event::done);
            break;
        case CmdType::snooze:
            printf("PHONE: snooze\n");
            handle(Event::snooze);
            break;
        case CmdType::setSong:
            printf("Alarm song -> %s\n", SONGS[cmd.song].name);
            if (currentState() == State::alerting) melodyStart(cmd.song, true, nowMs());  // switch live
            break;
        case CmdType::previewSong:
            // Never interrupt a real alarm with a preview.
            if (currentState() != State::alerting) melodyStart(cmd.song, false, nowMs());
            break;
    }
}

// runs on CORE 1 (called from lwIP inside wifiPoll on the network core)

// Wraps apiHandle
void httpHandler(const HttpRequest& req, HttpResponse& res) {
    ModelLock lock;
    apiHandle(req, res);
    bool added   = (strncmp(res.status, "201", 3) == 0);  // POST ok
    bool deleted = (strcmp(req.method, "DELETE") == 0 && strncmp(res.status, "200", 3) == 0); // DELETE ok
    if (added || deleted) saveNeeded = true;
}

// Hooks for api.cpp
bool phoneButton(Event e) {
    Cmd cmd{ e == Event::done ? CmdType::done : CmdType::snooze, 0 };
    return queue_try_add(&cmdQueue, &cmd);
}

int getSong() { return currentSong; }

void setSong(int song) {
    currentSong = song;
    saveNeeded = true;
    Cmd cmd{ CmdType::setSong, song };
    queue_try_add(&cmdQueue, &cmd);   // only for the live switch; the setting is already saved
}

void previewSong(int song) {
    Cmd cmd{ CmdType::previewSong, song };
    queue_try_add(&cmdQueue, &cmd);
}

// --------- helper functions ABOVE



// Blocking line read from USB serial (debug only). Only core 0 waits here;
// the network keeps running on core 1.
void readLine(char* buf, int size) {
    int n = 0;
    while (true) {
        int ch = (n == 0) ? getchar() : getchar_timeout_us(200000);
        if (ch == PICO_ERROR_TIMEOUT) break;
        if (ch == '\r' || ch == '\n') {
            if (n == 0) continue;
            break;
        }
        if (n < size - 1) buf[n++] = (char)ch;
    }
    buf[n] = '\0';
}

int main() {
    stdio_init_all();
    sleep_ms(2000);

    // Load reminders and the current song from flash (core 1 isn't running
    // yet, so no lock needed)
    if (loadReminders(ctrl.queue, currentSong)) {
        printf("Reminders loaded: %d, song: %s\n", ctrl.queue.size(), SONGS[currentSong].name);
    } else {
        printf("No saved reminders found.\n");
    }

    //sets up the pins
    pirInit(PIR_PIN);
    buzzerInit(BUZZER_PIN, BUZZER_FREQ_HZ);
    buttonInit(SNOOZE_PIN);
    buttonInit(DONE_PIN);

    // Start the network core. It joins Wi-Fi (retrying until it works) and
    // serves the API while this core runs the device: no more waiting up to
    // 30 s for Wi-Fi before the PIR and buttons work.
    sharedInit();
    ApiHooks hooks;
    hooks.nowMs = nowMs;
    hooks.queueEvent = phoneButton;
    hooks.getSong = getSong;
    hooks.setSong = setSong;
    hooks.previewSong = previewSong;
    apiInit(ctrl, hooks);
    netCoreStart(httpHandler);
    printf("CORE %u: device core running\n", get_core_num());

    handle(Event::tick);                    // starts FSM
    Output first;
    {
        ModelLock lock;                     // core 1 is already running: lock even here
        first = ctrl.getOutputs();
    }
    applyOutputs(first);

    Canvas canvas;
    canvas.clear(0);
    Hub75Pins pins;
    hub75_init(pins);

    while (true) {
        // Commands from the phone (queued by core 1), handled like the real buttons.
        Cmd cmd;
        while (queue_try_remove(&cmdQueue, &cmd)) runCommand(cmd);

        // anything that got changed, queue or song, gets saved into the flash
        saveIfNeeded();

        melodyUpdate(nowMs()); // advance the alarm song

        updateDisplay(pins, canvas);

        // serial monitor debug below
        int c = getchar_timeout_us(0);
        if (c == 'r') {
            Reminder r{};
            char line[16];
            printf("Reminder text: ");
            readLine(r.text, sizeof(r.text));
            printf("%s\nDue in how many seconds? ", r.text);
            readLine(line, sizeof(line));

            r.dueSec = nowMs() / 1000 + (uint32_t)atoi(line);
            uint32_t id;
            int size;
            {
                ModelLock lock;
                id = ctrl.queue.add(r);
                size = ctrl.queue.size();
                if (id != 0) saveNeeded = true;
            }
            if (id == 0) printf("\nQueue full!\n");
            else {
                printf("%s\nAdded #%lu, due at t=%lus, queue size = %d\n",
                       line, (unsigned long)id, (unsigned long)r.dueSec, size);
            }
        }
        if (c == 'd') handle(Event::done);
        if (c == 's') handle(Event::snooze);
        // debug above

        // checks the physical button pins
        if (buttonPressed(SNOOZE_PIN)) { printf("BTN: snooze\n"); handle(Event::snooze); }
        if (buttonPressed(DONE_PIN))   { printf("BTN: done\n");   handle(Event::done); }

        // PIR motion
        if (pirRead() && currentState() == State::armed) {
            printf("PIR: motion\n");
            handle(Event::motion);
        }

        // every pass ends with a tick, which advances the FSM with time
        handle(Event::tick);
    }
}
