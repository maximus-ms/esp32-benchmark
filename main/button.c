#include "button.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#define BUTTON_GPIO     CONFIG_BENCH_BUTTON_GPIO
#define DEBOUNCE_US     250000  // 250 ms

static SemaphoreHandle_t s_sem;
static int64_t s_last_isr_time;

static void IRAM_ATTR button_isr(void *arg)
{
    int64_t now = esp_timer_get_time();
    if (now - s_last_isr_time > DEBOUNCE_US) {
        s_last_isr_time = now;
        BaseType_t woken = pdFALSE;
        xSemaphoreGiveFromISR(s_sem, &woken);
        if (woken) portYIELD_FROM_ISR();
    }
}

void button_init(void)
{
    s_sem = xSemaphoreCreateBinary();

    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << BUTTON_GPIO,
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_NEGEDGE,
    };
    gpio_config(&cfg);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(BUTTON_GPIO, button_isr, NULL);
}

bool button_wait(TickType_t timeout)
{
    return xSemaphoreTake(s_sem, timeout) == pdTRUE;
}
