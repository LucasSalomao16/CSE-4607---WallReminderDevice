#pragma once
#include "httpparse.h"

// Starts core 1, which owns everything network: the Wi-Fi chip, lwIP and the
// HTTP server. It joins the hotspot (retrying until it works), serves
// requests through `handler`, rejoins if the link drops, and drives the
// onboard LED from the ledOn flag (sys/shared.h).
//
// Call from core 0 after apiInit() and sharedInit(). Returns immediately:
// core 0 carries on with the device while core 1 connects.
void netCoreStart(HttpHandler handler);
