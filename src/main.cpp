#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "core/controller.h"
#include "core/reminder_storage.h"
#include "drivers/buzzer.h"
#include "drivers/pir.h"
#include "drivers/button.h"
#include "drivers/wifi.h"
#include "wifi_secrets.h"
#include "net/httpparse.h"   // for HttpHandler

#include "display/canvas.h"
#include "display/hub75.h"
#include "display/text_layout.h"
#include "display/draw_text.h"

#include "net/httpserver.h"
#include "net/api.h"                       // NEW
#include "drivers/melody.h"
#include "audio/songs.h"

// ----- pins (move to config.h later)
constexpr uint BUZZER_PIN = 14;     // GP14 = physical pin 19
constexpr uint SNOOZE_PIN = 17;     // GP17 = physical pin 22
constexpr uint DONE_PIN = 16;       // GP16 = physical pin 21
constexpr uint BUZZER_FREQ_HZ = 2700;
constexpr uint PIR_PIN = 15;        // GP15 = physical pin 20

Controller ctrl;

// Set when the queue changed and should be written to flash. The actual write
// happens in the main loop (see "Deferred flash save" below), never inside a
// network callback: a flash erase stops the whole chip for ~50 ms with
// interrupts off, which must not happen in the middle of lwIP's recv handling.
static bool saveNeeded = false;

// Alarm song (index into SONGS in audio/songs.cpp). Set from the phone, saved to flash.
static int currentSong = DEFAULT_SONG;

// Done/Snooze pressed on the phone. Same idea as saveNeeded: the network
// callback only records it, the main loop calls handle() with it. (handle()
// -> applyOutputs() talks to the Wi-Fi chip for the LED, which must not
// happen from inside the Wi-Fi chip's own poll.)
static bool phoneEventPending = false;
static Event phoneEvent = Event::tick;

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

void applyOutputs(const Output& out) {
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, out.alarmOn);
    // Only called on state changes, so this (re)starts the song when the
    // alarm begins and stops it when it ends. melodyUpdate() in the loop plays it.
    if (out.alarmOn) melodyStart(currentSong, true, nowMs());
    else             melodyStop();
}

void updateDisplay(const Output& out, const Hub75Pins& pins, Canvas& canvas, const Controller& c) {
    canvas.clear(0);
    if (out.displayTxt) {
        const Reminder* current = c.currentReminder();
        if (current != nullptr) {
            TextLayout layout;
            layoutText(current->text, layout);
            drawLayoutCentered(canvas, layout, 0x00FFFFFF);
        }
    }
    hub75_draw_canvas(pins, canvas);
}

void handle(Event e) {
    State before = ctrl.getCurrentState();
    Output out = ctrl.eventOccur(e, nowMs());

    if (ctrl.getCurrentState() != before) {
        applyOutputs(out);
        printf("%s -> %s  [alarm=%d text=%d img=%d]\n",
               stateName(before), stateName(ctrl.getCurrentState()),
               out.alarmOn, out.displayTxt, out.displayImg);

        // NEW: Done removed (or rescheduled) a reminder -> persist the queue
        if (e == Event::done) saveNeeded = true;
    }
}

// Wraps apiHandle so any request that changed the queue gets saved.
// The server calls this instead of apiHandle directly; api.cpp stays pure C++.
// This runs INSIDE the lwIP recv callback, so it only raises the flag; the
// main loop does the flash write after the response is already on its way.
void httpHandler(const HttpRequest& req, HttpResponse& res) {
    apiHandle(req, res);
    bool added   = (strncmp(res.status, "201", 3) == 0);                                   // POST ok
    bool deleted = (strcmp(req.method, "DELETE") == 0 && strncmp(res.status, "200", 3) == 0); // DELETE ok
    if (added || deleted) saveNeeded = true;
}

// ---- hooks for api.cpp (all run inside the network callback: keep them tiny)
void phoneButton(Event e) {
    phoneEvent = e;
    phoneEventPending = true;
}

int getSong() { return currentSong; }

void setSong(int song) {
    currentSong = song;
    saveNeeded = true;
    printf("Alarm song -> %s\n", SONGS[song].name);
    if (ctrl.getCurrentState() == State::alerting) melodyStart(song, true, nowMs());  // switch live
}

void previewSong(int song) {
    // Never interrupt a real alarm with a preview.
    if (ctrl.getCurrentState() != State::alerting) melodyStart(song, false, nowMs());
}

// --------- helper functions ABOVE

// Blocking line read from USB serial (debug only: blocks wifiPoll while you type)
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
    sleep_ms(2000);                        // CHANGED: moved up so the prints below show on COM3

    if (loadReminders(ctrl.queue, currentSong)) {
        printf("Reminders loaded: %d, song: %s\n", ctrl.queue.size(), SONGS[currentSong].name);
    } else {
        printf("No saved reminders found.\n");
    }

    if (cyw43_arch_init()) {
        printf("Wi-Fi chip init failed (needed for the onboard LED)\n");
        return 1;
    }

    pirInit(PIR_PIN);
    buzzerInit(BUZZER_PIN, BUZZER_FREQ_HZ);
    buttonInit(SNOOZE_PIN);
    buttonInit(DONE_PIN);

    // CHANGED: only start the server if Wi-Fi actually connected
    if (connectWiFi(WIFI_SSID, WIFI_PASSWORD)) {
        ApiHooks hooks;
        hooks.nowMs       = nowMs;
        hooks.queueEvent  = phoneButton;
        hooks.getSong     = getSong;
        hooks.setSong     = setSong;
        hooks.previewSong = previewSong;
        apiInit(ctrl, hooks);
        httpServerStart(80, httpHandler);
    } else {
        printf("Wi-Fi failed: running without the web API\n");
    }

    applyOutputs(ctrl.eventOccur(Event::tick, nowMs()));   // starts FSM

    Canvas canvas;
    canvas.clear(0);
    Hub75Pins pins;
    hub75_init(pins);

    while (true) {
        wifiPoll();                         // must stay first

        // Deferred flash save: we are outside every lwIP callback here.
        if (saveNeeded) {
            saveNeeded = false;
            printf("Saving %d reminder(s) to flash...\n", ctrl.queue.size());
            if (saveReminders(ctrl.queue, currentSong)) printf("Saved.\n");
        }

        // Done/Snooze from the phone, handled exactly like the real buttons.
        if (phoneEventPending) {
            phoneEventPending = false;
            printf("PHONE: %s\n", phoneEvent == Event::done ? "done" : "snooze");
            handle(phoneEvent);
        }

        melodyUpdate(nowMs());              // advance the alarm song (non-blocking)

        updateDisplay(ctrl.getOutputs(), pins, canvas, ctrl);

        // Fake inputs from the serial monitor (debug)
        int c = getchar_timeout_us(0);
        if (c == 'r') {
            Reminder r{};
            char line[16];
            printf("Reminder text: ");
            readLine(r.text, sizeof(r.text));
            printf("%s\nDue in how many seconds? ", r.text);
            readLine(line, sizeof(line));

            r.dueSec = nowMs() / 1000 + (uint32_t)atoi(line);
            uint32_t id = ctrl.queue.add(r);
            if (id == 0) printf("\nQueue full!\n");
            else {
                printf("%s\nAdded #%lu, due at t=%lus, queue size = %d\n",
                       line, (unsigned long)id, (unsigned long)r.dueSec,
                       ctrl.queue.size());
                saveNeeded = true;
            }
        }
        if (c == 'd') handle(Event::done);
        if (c == 's') handle(Event::snooze);

        if (buttonPressed(SNOOZE_PIN)) { printf("BTN: snooze\n"); handle(Event::snooze); }
        if (buttonPressed(DONE_PIN))   { printf("BTN: done\n");   handle(Event::done); }

        // Motion: edges only. (CHANGED: deleted the armed && pirHigh() block)
        if (pirRead() && ctrl.getCurrentState() == State::armed) {
            printf("PIR: motion\n");
            handle(Event::motion);
        }

        handle(Event::tick);
    }
}