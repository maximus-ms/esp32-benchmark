#include "bench_crypto.h"
#include "esp_log.h"
#include "mbedtls/aes.h"
#include "mbedtls/sha256.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

static const char *TAG = "bench_crypto";

static volatile bool s_running;
static TaskHandle_t s_aes_task;
static TaskHandle_t s_sha_task;

static void aes_task(void *arg)
{
    mbedtls_aes_context ctx;
    mbedtls_aes_init(&ctx);

    uint8_t key[32];
    memset(key, 0x42, sizeof(key));
    mbedtls_aes_setkey_enc(&ctx, key, 256);

    uint8_t iv[16];
    uint8_t input[256], output[256];
    memset(input, 0xAA, sizeof(input));

    while (s_running) {
        memset(iv, 0, sizeof(iv));
        mbedtls_aes_crypt_cbc(&ctx, MBEDTLS_AES_ENCRYPT, sizeof(input), iv, input, output);
    }

    mbedtls_aes_free(&ctx);
    vTaskDelete(NULL);
}

static void sha_task(void *arg)
{
    uint8_t input[512];
    uint8_t hash[32];
    memset(input, 0x55, sizeof(input));

    while (s_running) {
        mbedtls_sha256(input, sizeof(input), hash, 0);
    }
    vTaskDelete(NULL);
}

void bench_crypto_start(const bench_profile_t *profile)
{
    if (!profile->crypto_aes && !profile->crypto_sha) return;

    s_running = true;

    if (profile->crypto_aes) {
        xTaskCreatePinnedToCore(aes_task, "crypto_aes", 4096, NULL, 5, &s_aes_task, 0);
        ESP_LOGI(TAG, "AES-256-CBC continuous encryption started");
    }
    if (profile->crypto_sha) {
        xTaskCreatePinnedToCore(sha_task, "crypto_sha", 4096, NULL, 5, &s_sha_task, 0);
        ESP_LOGI(TAG, "SHA-256 continuous hashing started");
    }
}

void bench_crypto_stop(void)
{
    s_running = false;
    vTaskDelay(pdMS_TO_TICKS(50));
    s_aes_task = NULL;
    s_sha_task = NULL;
}
