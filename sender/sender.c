// Written by GitHub: audtheshaud
#include "lwip/pbuf.h"
#include "lwip/udp.h"
#include "lwipopts.h"

#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include "hardware/gpio.h"
#include "include/password.h"

#define UDP_PORT 8787
#define TARGET_IP "172.30.226.219"
#define MAX_MESSAGE_LENGTH 5
#define BUTTON_GPIO 16

int main() {
    stdio_init_all();

    // init led
    // gpio_init(CYW43_WL_GPIO_LED_PIN);
    // gpio_set_dir(CYW43_WL_GPIO_LED_PIN, GPIO_OUT);
    bool led_state = true;

    if (cyw43_arch_init()) {
        printf("failed to initialize\n");
        return -1;
    }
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
            printf("bad auth\n");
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
    gpio_init(BUTTON_GPIO);
    gpio_set_dir(BUTTON_GPIO, GPIO_IN);
    gpio_pull_down(BUTTON_GPIO);

    // Connection to M5 Wi-Fi
    printf("Connected to %s\n", ssid);
    printf("\nReady, running httpd at %s\n", ip4addr_ntoa(netif_ip4_addr(netif_list)));
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 1);
    cyw43_arch_lwip_begin();
    printf("lwip begin...\n");

    udp_init();
    struct udp_pcb* sendpcb = udp_new();

    // Setting up ring
    ip_addr_t addr;
    ipaddr_aton(TARGET_IP,&addr);

    bool lock = true;
    char val[] = "ring";
    printf("Entering lock state...\n");
    cyw43_arch_lwip_end();

    while(lock){
        cyw43_arch_poll();
        sleep_ms(10);
        if (gpio_get(BUTTON_GPIO) == 1){
            struct pbuf* p =  pbuf_alloc(PBUF_TRANSPORT, MAX_MESSAGE_LENGTH+1, PBUF_RAM);
            char *message = (char *)p->payload;
            memset(message, 0, MAX_MESSAGE_LENGTH+1);
            snprintf(message, MAX_MESSAGE_LENGTH, "%s", val);
            err_t er = udp_sendto(sendpcb, p, &addr, UDP_PORT);
            if (er != ERR_OK) {
                    printf("Failed to send UDP packet! error=%d", er);
                    pbuf_free(p);
                    goto exit;
            } else {
                    printf("Sent packet %s\n", val);
                    pbuf_free(p);
            }
            sleep_ms(100);
        }
    }


exit:
    udp_remove(sendpcb);
    cyw43_arch_deinit();
    return 0;
}