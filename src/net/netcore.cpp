#include "netcore.h"
#include <cstdio>
#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "pico/flash.h"
#include "pico/cyw43_arch.h"
#include "drivers/wifi.h"
#include "httpserver.h"
#include "sys/shared.h"
#include "wifi_secrets.h"

// Core 1's own stack. The default is only 2 KB, and lwIP callbacks + the API's
// snprintf calls all run on it.
static uint32_t core1Stack[8 * 1024 / sizeof(uint32_t)];

static HttpHandler gHandler = nullptr;

constexpr uint32_t RETRY_MS = 5000;   // wait between failed join attempts

static void core1Main() {
    // Lets core 0 pause this core while it erases/programs flash (we run code
    // from flash, which is unreadable during a write). Without this, a save
    // from core 0 would crash core 1.
    flash_safe_execute_core_init();
    printf("CORE %u: network core started\n", get_core_num());

    // The Wi-Fi driver remembers which core initialised it, and every later
    // call (poll, connect, LED) must come from this same core.
    if (cyw43_arch_init()) {
        printf("NET: Wi-Fi chip init failed, network core stopping\n");
        return;
    }
    wifiStartStation();

    bool serverUp = false;
    bool linkWasUp = false;
    bool ledShown = false;
    uint32_t nextTryMs = 0;

    while (true) {
        wifiPoll();   // lwIP + the chip: TCP callbacks (and so the API) run in here

        // LED: core 0 decides, core 1 does it.
        bool want = ledOn.load();
        if (want != ledShown) {
            cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, want);
            ledShown = want;
        }

        bool up = wifiLinkUp();
        if (linkWasUp && !up) printf("NET: Wi-Fi link lost, will rejoin\n");
        linkWasUp = up;

        uint32_t now = to_ms_since_boot(get_absolute_time());
        if (!up && (int32_t)(now - nextTryMs) >= 0) {
            // Blocks this core for up to 30 s. That's the point of the split: core 0 keeps running the device meanwhile.
            if (connectWiFi(WIFI_SSID, WIFI_PASSWORD)) {
                linkWasUp = true;
                // The listening socket is bound to "any address", so it survives a rejoin: start it once.
                if (!serverUp) serverUp = httpServerStart(80, gHandler);
            } else {
                nextTryMs = to_ms_since_boot(get_absolute_time()) + RETRY_MS;
            }
        }
    }
}

void netCoreStart(HttpHandler handler) {
    gHandler = handler;
    multicore_launch_core1_with_stack(core1Main, core1Stack, sizeof(core1Stack));
}
