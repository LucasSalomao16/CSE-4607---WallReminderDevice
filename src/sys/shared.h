#pragma once
// Everything the two cores share, and the tools that make sharing safe.
//   CORE 0 "device":  PIR, buttons, Controller FSM, ReminderQueue, buzzer, melody, HUB75 display, flash saves, serial debug.
//   CORE 1 "network": Wi-Fi chip (cyw43), lwIP, HTTP server, api.cpp, the onboard LED (it is wired to the Wi-Fi chip).

#include <atomic>
#include <cstdint>
#include "pico/mutex.h"
#include "pico/util/queue.h"

enum class CmdType : uint8_t { done, snooze, setSong, previewSong };

struct Cmd {
    CmdType type;
    int song;            // for setSong / previewSong
};

extern mutex_t modelLock;
extern queue_t cmdQueue;
extern std::atomic<bool> ledOn;

// Call once on core 0, before core 1 is launched.
void sharedInit();

// Holds modelLock for as long as this object exists:
struct ModelLock {
    ModelLock()  { mutex_enter_blocking(&modelLock); }
    ~ModelLock() { mutex_exit(&modelLock); }
    ModelLock(const ModelLock&) = delete;
    ModelLock& operator=(const ModelLock&) = delete;
};
