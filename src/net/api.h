#pragma once
#include "httpparse.h"
#include "core/controller.h"

using NowMsFn = uint32_t (*)();

// Things api.cpp needs from main.cpp. api.cpp stays pure C++: it never
// touches hardware or flash, it only asks main to do it.
struct ApiHooks {
    NowMsFn nowMs;
    bool (*queueEvent)(Event e);   // Done/Snooze from the phone; core 0 handles it next loop pass. false = queue full
    int  (*getSong)();
    void (*setSong)(int song);     // also saves to flash (main sets saveNeeded)
    void (*previewSong)(int song); // play once on the buzzer
};

//call once at startup
void apiInit(Controller& ctrl, const ApiHooks& hooks);

void apiHandle(const HttpRequest& req, HttpResponse& res);
