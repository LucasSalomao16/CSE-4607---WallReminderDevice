#pragma once

// All of these talk to the Wi-Fi chip, so they must only be called from the
// core that called cyw43_arch_init() (core 1, see net/netcore.cpp).

void wifiStartStation();                                  // once, after cyw43_arch_init()
bool connectWiFi(const char* ssid, const char* password); // blocks up to 30 s
bool wifiLinkUp();                                        // joined and has an IP

void wifiPoll();
