#include "bench_memory.h"
#include "esp_log.h"
#include "esp_partition.h"
#include "spi_flash_mmap.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soc/soc_caps.h"
#include <stdlib.h>
#include <string.h>

static const char *TAG = "bench_mem";

static TaskHandle_t s_ram_task;
static TaskHandle_t s_flash_task;
static TaskHandle_t s_psram_task;
static volatile bool s_running;

#define RAM_BLOCK_SIZE   4096
#define FLASH_READ_SIZE  4096

static void ram_task(void *arg)
{
    uint8_t *buf = malloc(RAM_BLOCK_SIZE);
    if (!buf) {
        ESP_LOGE(TAG, "RAM alloc failed");
        vTaskDelete(NULL);
        return;
    }
    while (s_running) {
        memset(buf, 0xAA, RAM_BLOCK_SIZE);
        memcpy(buf, buf + RAM_BLOCK_SIZE / 2, RAM_BLOCK_SIZE / 2);
    }
    free(buf);
    vTaskDelete(NULL);
}

static void flash_task(void *arg)
{
    const esp_partition_t *part = esp_partition_find_first(
        ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, NULL);
    if (!part) {
        ESP_LOGE(TAG, "No data partition found for flash read bench");
        vTaskDelete(NULL);
        return;
    }

    uint8_t *buf = malloc(FLASH_READ_SIZE);
    if (!buf) {
        ESP_LOGE(TAG, "Flash read buffer alloc failed");
        vTaskDelete(NULL);
        return;
    }
    while (s_running) {
        esp_partition_read(part, 0, buf, FLASH_READ_SIZE);
    }
    free(buf);
    vTaskDelete(NULL);
}

static void psram_task(void *arg)
{
#if SOC_SPIRAM_SUPPORTED
    uint8_t *buf = heap_caps_malloc(RAM_BLOCK_SIZE, MALLOC_CAP_SPIRAM);
    if (!buf) {
        ESP_LOGW(TAG, "PSRAM alloc failed (not available?)");
        vTaskDelete(NULL);
        return;
    }
    while (s_running) {
        memset(buf, 0x55, RAM_BLOCK_SIZE);
        memcpy(buf + RAM_BLOCK_SIZE / 2, buf, RAM_BLOCK_SIZE / 2);
    }
    heap_caps_free(buf);
#else
    ESP_LOGW(TAG, "PSRAM not supported on this chip");
#endif
    vTaskDelete(NULL);
}

void bench_memory_start(const bench_profile_t *profile)
{
    if (!profile->memory_ram && !profile->memory_flash && !profile->memory_psram)
        return;

    s_running = true;

    if (profile->memory_ram) {
        xTaskCreatePinnedToCore(ram_task, "mem_ram", 4096, NULL, 5, &s_ram_task, 0);
        ESP_LOGI(TAG, "RAM stress started");
    }
    if (profile->memory_flash) {
        xTaskCreatePinnedToCore(flash_task, "mem_flash", 4096, NULL, 5, &s_flash_task, 0);
        ESP_LOGI(TAG, "Flash read stress started");
    }
    if (profile->memory_psram) {
        xTaskCreatePinnedToCore(psram_task, "mem_psram", 4096, NULL, 5, &s_psram_task, 0);
    }
}

void bench_memory_stop(void)
{
    s_running = false;
    vTaskDelay(pdMS_TO_TICKS(50));
    s_ram_task = NULL;
    s_flash_task = NULL;
    s_psram_task = NULL;
}
