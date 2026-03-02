/*
 * Uncomment BENCH_DEBUG to also mirror console output to USB-Serial-JTAG.
 * Handy for quick debugging: just plug USB and open monitor.
 * Comment out for clean power measurement (only dedicated UART TX pin active).
 */
// #define BENCH_DEBUG

#include <stdio.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_event.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "soc/soc_caps.h"

#if SOC_USB_SERIAL_JTAG_SUPPORTED
#include "hal/usb_serial_jtag_ll.h"
#endif

#include "bench_config.h"
#include "bench_wifi.h"
#include "bench_bt.h"
#include "bench_cpu.h"
#include "bench_memory.h"
#include "bench_periph.h"
#include "bench_crypto.h"
#include "bench_sleep.h"
#include "bench_led.h"
#include "button.h"
#include "indicator.h"

static const char *TAG = "bench";

RTC_DATA_ATTR static uint8_t s_bench_idx;
RTC_DATA_ATTR static bool s_rtc_valid;

static void print_chip_info(void)
{
    esp_chip_info_t ci;
    esp_chip_info(&ci);

    const char *model;
    switch (ci.model) {
    case CHIP_ESP32:   model = "ESP32";    break;
    case CHIP_ESP32S2: model = "ESP32-S2"; break;
    case CHIP_ESP32S3: model = "ESP32-S3"; break;
    case CHIP_ESP32C3: model = "ESP32-C3"; break;
    case CHIP_ESP32C6: model = "ESP32-C6"; break;
    case CHIP_ESP32H2: model = "ESP32-H2"; break;
    default:           model = "unknown";  break;
    }

    uint32_t flash_size = 0;
    esp_flash_get_size(NULL, &flash_size);

    printf("\n========================================\n");
    printf(" ESP32 Power Benchmark Tester\n");
    printf("========================================\n");
    printf(" Chip   : %s rev %d, %d core(s)\n", model, ci.revision, ci.cores);
    printf(" Flash  : %" PRIu32 " KB\n", flash_size / 1024);
    printf(" Heap   : %" PRIu32 " KB free\n", esp_get_free_heap_size() / 1024);
#if SOC_SPIRAM_SUPPORTED
    size_t psram = heap_caps_get_total_size(MALLOC_CAP_SPIRAM);
    if (psram) printf(" PSRAM  : %u KB\n", (unsigned)(psram / 1024));
#endif
    printf(" WiFi   : %s\n", SOC_WIFI_SUPPORTED ? "yes" : "no");
#ifdef CONFIG_BT_ENABLED
    printf(" BLE    : yes\n");
#else
    printf(" BLE    : no\n");
#endif
#ifdef CONFIG_ESP_CONSOLE_UART_CUSTOM
    printf(" Console: UART TX GPIO %d @ %d baud\n",
           CONFIG_ESP_CONSOLE_UART_TX_GPIO,
           CONFIG_ESP_CONSOLE_UART_BAUDRATE);
#endif
#ifdef BENCH_DEBUG
    printf(" USB dbg: ON (mirror to USB-Serial-JTAG)\n");
#else
    printf(" USB dbg: OFF (PHY disabled)\n");
#endif
    printf("========================================\n\n");
}

static void print_test_plan(void)
{
    printf("Tests: %u total. Press button to advance.\n", (unsigned)bench_list_count);
    printf("LED blinks = test number (1-based).\n\n");
    for (size_t i = 0; i < bench_list_count; i++) {
        printf("  %2u. %-20s %s\n", (unsigned)(i + 1),
               bench_list[i].name,
               bench_list[i].desc ? bench_list[i].desc : "");
    }
    printf("\n");
}

static void announce_test(uint8_t idx, const bench_profile_t *p)
{
    printf("----------------------------------------\n");
    printf("[%u/%u] %s\n", (unsigned)(idx + 1), (unsigned)bench_list_count, p->name);
    if (p->desc) printf("  %s\n", p->desc);
    printf("----------------------------------------\n");
}

static void stop_all(void)
{
    bench_wifi_stop();
    bench_bt_stop();
    bench_cpu_stop();
    bench_memory_stop();
    bench_periph_stop();
    bench_crypto_stop();
    bench_led_stop();
}

static void apply_profile(const bench_profile_t *p)
{
    announce_test(s_bench_idx, p);

    bench_cpu_start(p);
    bench_wifi_start(p);
    bench_bt_start(p);
    bench_memory_start(p);
    bench_periph_start(p);
    bench_crypto_start(p);
    bench_led_start(p);

    if (p->deep_sleep || p->light_sleep) {
        bench_sleep_enter(p);
    }
}

static void advance_index(void)
{
    s_bench_idx = (s_bench_idx + 1) % bench_list_count;
}

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }
    esp_event_loop_create_default();

#if SOC_USB_SERIAL_JTAG_SUPPORTED && !defined(BENCH_DEBUG)
    usb_serial_jtag_ll_phy_enable_pad(false);
#endif

    vTaskPrioritySet(NULL, configMAX_PRIORITIES - 1);

    indicator_init();
    button_init();

    esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
    bool woke_from_sleep = (cause != ESP_SLEEP_WAKEUP_UNDEFINED) && s_rtc_valid;

    if (woke_from_sleep) {
        advance_index();
    } else {
        s_bench_idx = 0;
        s_rtc_valid = true;
        print_chip_info();
        print_test_plan();
    }

    indicator_blink(s_bench_idx + 1);
    apply_profile(&bench_list[s_bench_idx]);

    while (1) {
        button_wait(portMAX_DELAY);
        stop_all();
        advance_index();
        indicator_blink(s_bench_idx + 1);
        apply_profile(&bench_list[s_bench_idx]);
    }
}
