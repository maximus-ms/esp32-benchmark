#include "bench_config.h"
#include "soc/soc_caps.h"
#include "sdkconfig.h"

/*
 * Benchmark list -- built automatically from Kconfig "Enabled Tests" toggles.
 * Disable individual tests via `idf.py menuconfig` -> Benchmark Configuration
 * -> Enabled Tests.  By default every test available on the target chip is ON.
 */

const bench_profile_t bench_list[] = {

#ifdef CONFIG_BENCH_TEST_IDLE
    { .name = "idle",
      .desc = "Baseline: no workload, CPU idle" },
#endif

#ifdef CONFIG_BENCH_TEST_WIFI_CONNECT
    { .name = "wifi_connect",
      .desc = "WiFi STA connected to AP, modem sleep OFF",
      .wifi_connect = true },
#endif

#ifdef CONFIG_BENCH_TEST_WIFI_SCAN
    { .name = "wifi_scan",
      .desc = "Continuous WiFi AP scan",
      .wifi_scan = true },
#endif

#ifdef CONFIG_BENCH_TEST_WIFI_MODEM_MIN
    { .name = "wifi_modem_min",
      .desc = "WiFi connected, modem sleep MIN",
      .wifi_connect = true, .wifi_modem_sleep = 1 },
#endif

#ifdef CONFIG_BENCH_TEST_WIFI_MODEM_MAX
    { .name = "wifi_modem_max",
      .desc = "WiFi connected, modem sleep MAX",
      .wifi_connect = true, .wifi_modem_sleep = 2 },
#endif

#ifdef CONFIG_BENCH_TEST_BT_SCAN
    { .name = "bt_scan",
      .desc = "BLE continuous active scan",
      .bt_scan = true },
#endif

#ifdef CONFIG_BENCH_TEST_BT_ADVERTISE
    { .name = "bt_advertise",
      .desc = "BLE non-connectable advertising",
      .bt_advertise = true },
#endif

#ifdef CONFIG_BENCH_TEST_CPU0_MAX
    { .name = "cpu0_max",
      .desc = "Core 0 100%% load, default frequency",
      .cpu_load_core0 = true },
#endif

#ifdef CONFIG_BENCH_TEST_CPU0_80
    { .name = "cpu0_80mhz",
      .desc = "Core 0 100%% load, 80 MHz",
      .cpu_load_core0 = true, .cpu_freq_mhz = 80 },
#endif

#ifdef CONFIG_BENCH_TEST_CPU_BOTH
    { .name = "cpu_both",
      .desc = "Both cores 100%% load, default frequency",
      .cpu_load_core0 = true, .cpu_load_core1 = true },
#endif

#ifdef CONFIG_BENCH_TEST_MEM_RAM
    { .name = "mem_ram",
      .desc = "RAM stress: malloc + memset + memcpy loop",
      .memory_ram = true },
#endif

#ifdef CONFIG_BENCH_TEST_MEM_FLASH
    { .name = "mem_flash",
      .desc = "SPI flash continuous read",
      .memory_flash = true },
#endif

#ifdef CONFIG_BENCH_TEST_MEM_PSRAM
    { .name = "mem_psram",
      .desc = "PSRAM stress: alloc + memset + memcpy loop",
      .memory_psram = true },
#endif

#ifdef CONFIG_BENCH_TEST_UART_TX
    { .name = "uart_tx",
      .desc = "UART TX continuous stream @ 115200",
      .periph_uart_tx = true },
#endif

#ifdef CONFIG_BENCH_TEST_ADC
    { .name = "adc_read",
      .desc = "ADC oneshot continuous read loop",
      .periph_adc = true },
#endif

#ifdef CONFIG_BENCH_TEST_SPI
    { .name = "spi_master",
      .desc = "SPI master continuous TX @ 10 MHz",
      .periph_spi = true },
#endif

#ifdef CONFIG_BENCH_TEST_PWM
    { .name = "pwm",
      .desc = "LEDC PWM output",
      .periph_pwm = true },
#endif

#ifdef CONFIG_BENCH_TEST_GPIO_TOGGLE
    { .name = "gpio_toggle",
      .desc = "GPIO toggle at max speed",
      .periph_gpio_toggle = true },
#endif

#ifdef CONFIG_BENCH_TEST_CRYPTO_AES
    { .name = "crypto_aes",
      .desc = "AES-256-CBC encryption loop (HW accelerated)",
      .crypto_aes = true },
#endif

#ifdef CONFIG_BENCH_TEST_CRYPTO_SHA
    { .name = "crypto_sha",
      .desc = "SHA-256 hashing loop (HW accelerated)",
      .crypto_sha = true },
#endif

#ifdef CONFIG_BENCH_TEST_DEEP_SLEEP
    { .name = "deep_sleep",
      .desc = "Deep sleep, button wakes to next test",
      .deep_sleep = true },
#endif

#ifdef CONFIG_BENCH_TEST_LIGHT_SLEEP
    { .name = "light_sleep",
      .desc = "Automatic light sleep, button wakes to next test",
      .light_sleep = true },
#endif

#ifdef CONFIG_BENCH_TEST_LED
    { .name = "led_on",
      .desc = "LED constantly on",
      .led_on = true },
#endif

#ifdef CONFIG_BENCH_TEST_FULL_LOAD
    { .name = "full_load",
      .desc = "Combo: CPU + WiFi + SPI + AES + LED",
      .cpu_load_core0 = true,
#if SOC_CPU_CORES_NUM > 1
      .cpu_load_core1 = true,
#endif
#if SOC_WIFI_SUPPORTED
      .wifi_connect = true,
#endif
      .periph_spi = true,
      .crypto_aes = true,
      .led_on = true },
#endif

};

const size_t bench_list_count = sizeof(bench_list) / sizeof(bench_list[0]);
