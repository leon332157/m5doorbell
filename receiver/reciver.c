// Written by GitHub: leon332157
#include "include/lwipopts.h"
#include "include/password.h"
#include "lwip/apps/mdns.h"
#include "lwip/pbuf.h"
#include "lwip/udp.h"
#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"
#include <stdio.h>

#define UDP_PORT 8787
#define DOORBELL_PIN 16

void ring() {
    printf("Ding Dong!\n");
    gpio_put(DOORBELL_PIN, 1);
    sleep_ms(80);
    gpio_put(DOORBELL_PIN, 0);
}

void RcvFromUDP(void* arg, struct udp_pcb* pcb, struct pbuf* p,
    const ip_addr_t* addr, u16_t port) {

    printf("received from %d.%d.%d.%d port=%d\n", addr->addr & 0xff,
        (addr->addr >> 8) & 0xff,
        (addr->addr >> 16) & 0xff,
        addr->addr >> 24, port);

    printf("Length = %d , Total Length = %d\n", p->len, p->tot_len);
    printf("payload -> %s\n", (char*)p->payload);
    if (memcmp(p->payload, "ring", 4) == 0) {
        ring();
    }
    pbuf_free(p);
}

void netifStatusChangeCallback() {
    mdns_resp_netif_settings_changed(netif_list);
}

int main() {
    stdio_init_all();

    // init led
    bool led_state = true;
    gpio_init(DOORBELL_PIN);
    gpio_set_dir(DOORBELL_PIN, GPIO_OUT);

    if (cyw43_arch_init()) {
        printf("failed to initialize\n");
        return -1;
    }
    netif_set_hostname(&cyw43_state.netif[0], "pico-doorbell");
    cyw43_arch_enable_sta_mode();
    for (int i = 0; i < 3; i++) {
        int attempt = cyw43_arch_wifi_connect_timeout_ms(ssid, password, CYW43_AUTH_WPA2_MIXED_PSK, 10000);
        if (attempt == PICO_ERROR_TIMEOUT) {
            printf("timeout\n");
            while (true) {
                cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, led_state);
                led_state = !led_state;
                sleep_ms(250);
            }
            return -1;
        } else if (attempt == PICO_ERROR_BADAUTH) {
            printf("bad auth\n");
            while (true) {
                cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, led_state);
                led_state = !led_state;
                sleep_ms(500);
            }
            return -1;
        } else if (attempt) {
            printf("failed to connect %d\n", attempt);
            while (true) {
                cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, led_state);
                led_state = !led_state;
                sleep_ms(1000);
            }
            return -1;
        } else {
            break;
        }
    }
    printf("Connected to %s\n", ssid);
    printf("\nReady, running httpd at %s\n", ip4addr_ntoa(netif_ip4_addr(netif_list)));
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 1);
    netif_set_status_callback(netif_list, (netif_status_callback_fn)netifStatusChangeCallback);
    mdns_resp_init();
    mdns_resp_add_netif(netif_list, "pico-doorbell");
    mdns_resp_add_service(netif_list, "pico-doorbell", "_doorbell", DNSSD_PROTO_UDP, UDP_PORT, NULL, NULL);
    ring();
    cyw43_arch_lwip_begin();
    mdns_resp_announce(netif_list);
    udp_init();
    struct udp_pcb* recvpcb = udp_new();
    err_t err = udp_bind(recvpcb, IP_ADDR_ANY, UDP_PORT);
    if (err != ERR_OK) {
        printf("UDP bind failed\n");
        cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 0);
        goto exit;
    }
    udp_recv(recvpcb, RcvFromUDP, NULL);

    while (true) {
        cyw43_arch_poll();
        sleep_ms(10);
    }

exit:
    cyw43_arch_lwip_end();
    udp_remove(recvpcb);
    mdns_resp_remove_netif(netif_list);
    cyw43_arch_deinit();
    return 0;
}