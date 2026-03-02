#include "sdkconfig.h"

#ifdef CONFIG_BT_ENABLED

#include "bench_bt.h"
#include "esp_bt.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/ble_gap.h"
#include "host/util/util.h"
#include "esp_log.h"
#include "esp_nimble_hci.h"
#include <string.h>

static const char *TAG = "bench_bt";
static bool s_bt_inited;
static bool s_scanning;
static bool s_advertising;

static int gap_event_handler(struct ble_gap_event *event, void *arg)
{
    switch (event->type) {
    case BLE_GAP_EVENT_DISC:
        break;
    case BLE_GAP_EVENT_DISC_COMPLETE:
        if (s_scanning) {
            struct ble_gap_disc_params disc_params = {
                .passive = 0,
                .filter_duplicates = 0,
                .itvl = 0x50,
                .window = 0x30,
            };
            ble_gap_disc(BLE_OWN_ADDR_PUBLIC, BLE_HS_FOREVER, &disc_params, gap_event_handler, NULL);
        }
        break;
    default:
        break;
    }
    return 0;
}

static void nimble_host_task(void *param)
{
    nimble_port_run();
    nimble_port_freertos_deinit();
}

static void on_sync(void)
{
    ble_hs_util_ensure_addr(0);
    ESP_LOGI(TAG, "NimBLE host synced");
}

static void bt_init_common(void)
{
    if (s_bt_inited) return;

    esp_err_t ret = nimble_port_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "nimble_port_init failed: %s", esp_err_to_name(ret));
        return;
    }

    ble_hs_cfg.sync_cb = on_sync;

    nimble_port_freertos_init(nimble_host_task);
    vTaskDelay(pdMS_TO_TICKS(500));
    s_bt_inited = true;
}

void bench_bt_start(const bench_profile_t *profile)
{
    if (!profile->bt_scan && !profile->bt_advertise) return;

    bt_init_common();

    if (profile->bt_scan) {
        struct ble_gap_disc_params disc_params = {
            .passive = 0,
            .filter_duplicates = 0,
            .itvl = 0x50,
            .window = 0x30,
        };
        s_scanning = true;
        ble_gap_disc(BLE_OWN_ADDR_PUBLIC, BLE_HS_FOREVER, &disc_params, gap_event_handler, NULL);
        ESP_LOGI(TAG, "BLE continuous scan started");
    }

    if (profile->bt_advertise) {
        struct ble_hs_adv_fields fields = {};
        fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
        fields.name = (uint8_t *)CONFIG_BENCH_BT_DEVICE_NAME;
        fields.name_len = strlen(CONFIG_BENCH_BT_DEVICE_NAME);
        fields.name_is_complete = 1;
        ble_gap_adv_set_fields(&fields);

        struct ble_gap_adv_params adv_params = {
            .conn_mode = BLE_GAP_CONN_MODE_NON,
            .disc_mode = BLE_GAP_DISC_MODE_GEN,
            .itvl_min  = 0x20,
            .itvl_max  = 0x40,
        };
        s_advertising = true;
        ble_gap_adv_start(BLE_OWN_ADDR_PUBLIC, NULL, BLE_HS_FOREVER, &adv_params, gap_event_handler, NULL);
        ESP_LOGI(TAG, "BLE advertising started");
    }
}

void bench_bt_stop(void)
{
    if (!s_bt_inited) return;

    if (s_scanning) {
        ble_gap_disc_cancel();
        s_scanning = false;
    }
    if (s_advertising) {
        ble_gap_adv_stop();
        s_advertising = false;
    }

    nimble_port_stop();
    nimble_port_deinit();
    s_bt_inited = false;
}

#endif // CONFIG_BT_ENABLED
