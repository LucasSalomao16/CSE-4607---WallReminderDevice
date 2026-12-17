#include "wifi.h"
#include <cstdio>
#include <pico/cyw43_arch.h>
#include <lwip/netif.h>
#include <lwip/ip4_addr.h>

void wifiStartStation() {
    // Station mode = join an access point (the phone hotspot)
    cyw43_arch_enable_sta_mode();
}

bool connectWiFi(const char* ssid, const char* password) {
    int err = cyw43_arch_wifi_connect_timeout_ms(ssid, password, CYW43_AUTH_WPA2_AES_PSK, 30000);
    if (err) {
        // (Used to call connect a second time just to print the code: another 30 s.)
        printf("NET: Wi-Fi connect failed, err %d\n", err);
        return false;
    }
    printf("NET: connected to Wi-Fi\n");

    if (netif_default == nullptr) {
        printf("NET: no default network interface\n");
        return false;
    }
    printf("IP Address: %s\n", ip4addr_ntoa(netif_ip4_addr(netif_default)));
    return true;
}

bool wifiLinkUp() {
    return cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA) == CYW43_LINK_UP;
}

void wifiPoll(){
    cyw43_arch_poll();
}
