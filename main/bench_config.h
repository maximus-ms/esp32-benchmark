#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

typedef struct {
    const char *name;
    const char *desc;
    // WiFi
    bool wifi_connect;
    bool wifi_scan;
    uint8_t wifi_modem_sleep;   // 0=off, 1=min, 2=max
    int8_t  wifi_tx_power;      // dBm*4 value passed to esp_wifi_set_max_tx_power(); 0=default
    // Bluetooth (ignored if SOC has no BLE)
    bool bt_scan;
    bool bt_advertise;
    // CPU
    bool cpu_load_core0;
    bool cpu_load_core1;        // ignored on single-core chips
    uint16_t cpu_freq_mhz;      // 0=keep default, else 80/160/240
    // Memory
    bool memory_flash;
    bool memory_ram;
    bool memory_psram;
    // Peripherals
    bool periph_uart_tx;
    bool periph_adc;
    bool periph_spi;
    bool periph_pwm;
    bool periph_gpio_toggle;
    // Crypto
    bool crypto_aes;
    bool crypto_sha;
    // Sleep
    bool deep_sleep;
    bool light_sleep;
    // Other
    bool led_on;
} bench_profile_t;

extern const bench_profile_t bench_list[];
extern const size_t bench_list_count;
