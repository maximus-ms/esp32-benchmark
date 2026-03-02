#include "bench_sleep.h"
#include "esp_sleep.h"
#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "esp_log.h"
#include "soc/soc_caps.h"

static const char *TAG = "bench_sleep";

static void configure_deep_wakeup(void)
{
    const int btn = CONFIG_BENCH_BUTTON_GPIO;

#if SOC_PM_SUPPORT_EXT0_WAKEUP
    if (rtc_gpio_is_valid_gpio(btn)) {
        esp_sleep_enable_ext0_wakeup(btn, 0);
        ESP_LOGI(TAG, "Deep wakeup: ext0 on GPIO %d (low)", btn);
        return;
    }
#endif

#if SOC_PM_SUPPORT_EXT1_WAKEUP
    if (rtc_gpio_is_valid_gpio(btn)) {
        esp_sleep_enable_ext1_wakeup(1ULL << btn, ESP_EXT1_WAKEUP_ALL_LOW);
        ESP_LOGI(TAG, "Deep wakeup: ext1 on GPIO %d (low)", btn);
        return;
    }
#endif

#if SOC_GPIO_SUPPORT_DEEPSLEEP_WAKEUP
    esp_deep_sleep_enable_gpio_wakeup(1ULL << btn, ESP_GPIO_WAKEUP_GPIO_LOW);
    gpio_pullup_en(btn);
    ESP_LOGI(TAG, "Deep wakeup: deep_sleep_gpio on GPIO %d (low)", btn);
    return;
#endif

    ESP_LOGW(TAG, "No deep sleep wakeup source available for GPIO %d", btn);
}

static void configure_light_wakeup(void)
{
    const int btn = CONFIG_BENCH_BUTTON_GPIO;
    gpio_wakeup_enable(btn, GPIO_INTR_LOW_LEVEL);
    esp_sleep_enable_gpio_wakeup();
    ESP_LOGI(TAG, "Light wakeup: gpio on GPIO %d (low level)", btn);
}

void bench_sleep_enter(const bench_profile_t *profile)
{
    if (!profile->deep_sleep && !profile->light_sleep) return;

    if (profile->deep_sleep) {
        configure_deep_wakeup();
        ESP_LOGI(TAG, "Entering deep sleep...");
        esp_deep_sleep_start();
    }

    if (profile->light_sleep) {
        configure_light_wakeup();
        ESP_LOGI(TAG, "Entering light sleep...");
        esp_light_sleep_start();
        ESP_LOGI(TAG, "Woke from light sleep, cause=%d", esp_sleep_get_wakeup_cause());
    }
}
