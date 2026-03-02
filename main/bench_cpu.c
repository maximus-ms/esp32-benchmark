#include "bench_cpu.h"
#include "esp_pm.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soc/soc_caps.h"

static const char *TAG = "bench_cpu";
static TaskHandle_t s_core0_task;
static TaskHandle_t s_core1_task;
static volatile bool s_running;

static void cpu_burn_task(void *arg)
{
    volatile uint32_t x = 0;
    while (s_running) {
        x++;
    }
    (void)x;
    vTaskDelete(NULL);
}

void bench_cpu_start(const bench_profile_t *profile)
{
    if (!profile->cpu_load_core0 && !profile->cpu_load_core1 && !profile->cpu_freq_mhz)
        return;

    if (profile->cpu_freq_mhz) {
#if SOC_CPU_CORES_NUM > 1
        esp_pm_config_t pm_cfg = {
            .max_freq_mhz = profile->cpu_freq_mhz,
            .min_freq_mhz = profile->cpu_freq_mhz,
        };
#else
        esp_pm_config_t pm_cfg = {
            .max_freq_mhz = profile->cpu_freq_mhz,
            .min_freq_mhz = profile->cpu_freq_mhz,
        };
#endif
        esp_err_t err = esp_pm_configure(&pm_cfg);
        if (err == ESP_OK) {
            ESP_LOGI(TAG, "CPU frequency set to %u MHz", profile->cpu_freq_mhz);
        } else {
            ESP_LOGW(TAG, "Failed to set CPU freq %u MHz: %s",
                     profile->cpu_freq_mhz, esp_err_to_name(err));
        }
    }

    s_running = true;

    if (profile->cpu_load_core0) {
        xTaskCreatePinnedToCore(cpu_burn_task, "cpu_burn0", 2048, NULL,
                                configMAX_PRIORITIES - 2, &s_core0_task, 0);
        ESP_LOGI(TAG, "CPU load on core 0 started");
    }

#if SOC_CPU_CORES_NUM > 1
    if (profile->cpu_load_core1) {
        xTaskCreatePinnedToCore(cpu_burn_task, "cpu_burn1", 2048, NULL,
                                configMAX_PRIORITIES - 2, &s_core1_task, 1);
        ESP_LOGI(TAG, "CPU load on core 1 started");
    }
#endif
}

void bench_cpu_stop(void)
{
    s_running = false;
    vTaskDelay(pdMS_TO_TICKS(50));
    s_core0_task = NULL;
    s_core1_task = NULL;
}
