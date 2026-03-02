#include "soc/soc_caps.h"

#if SOC_WIFI_SUPPORTED

#include "bench_wifi.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include <string.h>

static const char *TAG = "bench_wifi";

static TaskHandle_t s_scan_task;
static bool s_running;
static bool s_wifi_inited;
static EventGroupHandle_t s_wifi_events;
#define CONNECTED_BIT BIT0

static void wifi_event_handler(void *arg, esp_event_base_t base,
                               int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        xEventGroupSetBits(s_wifi_events, CONNECTED_BIT);
    }
}

static void wifi_init_common(void)
{
    if (s_wifi_inited) return;
    s_wifi_events = xEventGroupCreate();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event_handler, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event_handler, NULL);

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    s_wifi_inited = true;
}

static void scan_task(void *arg)
{
    while (s_running) {
        wifi_scan_config_t scan_cfg = { .show_hidden = true };
        esp_wifi_scan_start(&scan_cfg, true);

        uint16_t ap_count = 0;
        esp_wifi_scan_get_ap_num(&ap_count);
        esp_wifi_scan_get_ap_records(&ap_count, NULL);
        ESP_LOGD(TAG, "scan found %u APs", ap_count);

        vTaskDelay(pdMS_TO_TICKS(100));
    }
    vTaskDelete(NULL);
}

void bench_wifi_start(const bench_profile_t *profile)
{
    if (!profile->wifi_connect && !profile->wifi_scan) return;

    s_running = true;
    wifi_init_common();

    if (profile->wifi_connect) {
        wifi_config_t wcfg = {};
        strncpy((char *)wcfg.sta.ssid, CONFIG_BENCH_WIFI_SSID, sizeof(wcfg.sta.ssid));
        strncpy((char *)wcfg.sta.password, CONFIG_BENCH_WIFI_PASSWORD, sizeof(wcfg.sta.password));
        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wcfg));
        ESP_ERROR_CHECK(esp_wifi_start());
        esp_wifi_connect();

        xEventGroupWaitBits(s_wifi_events, CONNECTED_BIT, false, true, pdMS_TO_TICKS(15000));

        if (profile->wifi_tx_power) {
            esp_wifi_set_max_tx_power(profile->wifi_tx_power);
        }

        if (profile->wifi_modem_sleep == 1) {
            esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
        } else if (profile->wifi_modem_sleep == 2) {
            esp_wifi_set_ps(WIFI_PS_MAX_MODEM);
        } else {
            esp_wifi_set_ps(WIFI_PS_NONE);
        }

        ESP_LOGI(TAG, "WiFi connected, modem_sleep=%d tx_pwr=%d",
                 profile->wifi_modem_sleep, profile->wifi_tx_power);
    } else {
        ESP_ERROR_CHECK(esp_wifi_start());
    }

    if (profile->wifi_scan) {
        xTaskCreatePinnedToCore(scan_task, "wifi_scan", 4096, NULL, 5, &s_scan_task, 0);
    }
}

void bench_wifi_stop(void)
{
    s_running = false;
    if (s_scan_task) {
        vTaskDelay(pdMS_TO_TICKS(200));
        s_scan_task = NULL;
    }
    if (s_wifi_inited) {
        esp_wifi_disconnect();
        esp_wifi_stop();
        esp_wifi_deinit();
        esp_event_handler_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event_handler);
        esp_event_handler_unregister(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event_handler);
        if (s_wifi_events) {
            vEventGroupDelete(s_wifi_events);
            s_wifi_events = NULL;
        }
        s_wifi_inited = false;
    }
}

#endif // SOC_WIFI_SUPPORTED
