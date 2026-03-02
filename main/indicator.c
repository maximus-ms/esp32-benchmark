#include "indicator.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define LED_GPIO    CONFIG_BENCH_LED_GPIO
#define DOT_MS      CONFIG_BENCH_BLINK_ON_MS
#define DASH_MS     (DOT_MS * 4)
#define GAP_MS      CONFIG_BENCH_BLINK_OFF_MS
#define PAUSE_MS    CONFIG_BENCH_BLINK_PAUSE_MS

#define DASH_VALUE  5

#ifdef CONFIG_BENCH_LED_INVERTED
#define LED_ON  0
#define LED_OFF 1
#else
#define LED_ON  1
#define LED_OFF 0
#endif

void indicator_init(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << LED_GPIO,
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    gpio_config(&cfg);
    gpio_set_level(LED_GPIO, LED_OFF);
}

static void blink_once(uint32_t on_ms)
{
    gpio_set_level(LED_GPIO, LED_ON);
    vTaskDelay(pdMS_TO_TICKS(on_ms));
    gpio_set_level(LED_GPIO, LED_OFF);
    vTaskDelay(pdMS_TO_TICKS(GAP_MS));
}

void indicator_blink(uint8_t number)
{
    uint8_t dashes = number / DASH_VALUE;
    uint8_t dots   = number % DASH_VALUE;

    for (uint8_t i = 0; i < dashes; i++) {
        blink_once(DASH_MS);
    }
    for (uint8_t i = 0; i < dots; i++) {
        blink_once(DOT_MS);
    }

    vTaskDelay(pdMS_TO_TICKS(PAUSE_MS));
}
