#include "bench_periph.h"
#include "driver/uart.h"
#include "driver/ledc.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

static const char *TAG = "bench_periph";

static volatile bool s_running;
static TaskHandle_t s_uart_task;
static TaskHandle_t s_adc_task;
static TaskHandle_t s_spi_task;
static TaskHandle_t s_gpio_task;
static spi_device_handle_t s_spi_dev;
static adc_oneshot_unit_handle_t s_adc_handle;
static bool s_pwm_inited;

/* ---------- UART TX ---------- */

static void uart_tx_task(void *arg)
{
    const uint8_t pattern[] = "BENCHMARKTX\r\n";
    while (s_running) {
        uart_write_bytes(CONFIG_BENCH_UART_PORT_NUM, pattern, sizeof(pattern) - 1);
    }
    vTaskDelete(NULL);
}

/* ---------- ADC ---------- */

static void adc_task(void *arg)
{
    int raw;
    while (s_running) {
        adc_oneshot_read(s_adc_handle, CONFIG_BENCH_ADC_CHANNEL, &raw);
    }
    vTaskDelete(NULL);
}

/* ---------- SPI ---------- */

static void spi_task(void *arg)
{
    uint8_t tx_buf[64];
    memset(tx_buf, 0xAB, sizeof(tx_buf));
    spi_transaction_t txn = {
        .length    = sizeof(tx_buf) * 8,
        .tx_buffer = tx_buf,
    };
    while (s_running) {
        spi_device_transmit(s_spi_dev, &txn);
    }
    vTaskDelete(NULL);
}

/* ---------- GPIO toggle ---------- */

static void gpio_toggle_task(void *arg)
{
    const int pin = CONFIG_BENCH_GPIO_TOGGLE_PIN;
    bool level = false;
    while (s_running) {
        gpio_set_level(pin, level);
        level = !level;
    }
    vTaskDelete(NULL);
}

/* ---------- Public API ---------- */

void bench_periph_start(const bench_profile_t *profile)
{
    s_running = true;

    /* UART TX */
    if (profile->periph_uart_tx) {
        uart_config_t ucfg = {
            .baud_rate  = 115200,
            .data_bits  = UART_DATA_8_BITS,
            .parity     = UART_PARITY_DISABLE,
            .stop_bits  = UART_STOP_BITS_1,
            .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE,
            .source_clk = UART_SCLK_DEFAULT,
        };
        uart_driver_install(CONFIG_BENCH_UART_PORT_NUM, 256, 256, 0, NULL, 0);
        uart_param_config(CONFIG_BENCH_UART_PORT_NUM, &ucfg);
        uart_set_pin(CONFIG_BENCH_UART_PORT_NUM, CONFIG_BENCH_UART_TX_GPIO,
                     UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
        xTaskCreatePinnedToCore(uart_tx_task, "uart_tx", 2048, NULL, 5, &s_uart_task, 0);
        ESP_LOGI(TAG, "UART TX on GPIO %d started", CONFIG_BENCH_UART_TX_GPIO);
    }

    /* ADC */
    if (profile->periph_adc) {
        adc_oneshot_unit_init_cfg_t adc_cfg = {
            .unit_id = (CONFIG_BENCH_ADC_UNIT == 1) ? ADC_UNIT_1 : ADC_UNIT_2,
        };
        adc_oneshot_new_unit(&adc_cfg, &s_adc_handle);

        adc_oneshot_chan_cfg_t ch_cfg = {
            .atten    = ADC_ATTEN_DB_12,
            .bitwidth = ADC_BITWIDTH_DEFAULT,
        };
        adc_oneshot_config_channel(s_adc_handle, CONFIG_BENCH_ADC_CHANNEL, &ch_cfg);
        xTaskCreatePinnedToCore(adc_task, "adc_read", 2048, NULL, 5, &s_adc_task, 0);
        ESP_LOGI(TAG, "ADC continuous read started");
    }

    /* SPI master */
    if (profile->periph_spi) {
        spi_bus_config_t bus_cfg = {
            .mosi_io_num   = CONFIG_BENCH_SPI_MOSI_GPIO,
            .sclk_io_num   = CONFIG_BENCH_SPI_CLK_GPIO,
            .miso_io_num   = -1,
            .quadwp_io_num = -1,
            .quadhd_io_num = -1,
        };
        spi_host_device_t host = SPI2_HOST;
        spi_bus_initialize(host, &bus_cfg, SPI_DMA_CH_AUTO);

        spi_device_interface_config_t dev_cfg = {
            .clock_speed_hz = 10 * 1000 * 1000,
            .mode           = 0,
            .spics_io_num   = CONFIG_BENCH_SPI_CS_GPIO,
            .queue_size     = 1,
        };
        spi_bus_add_device(host, &dev_cfg, &s_spi_dev);
        xTaskCreatePinnedToCore(spi_task, "spi_tx", 4096, NULL, 5, &s_spi_task, 0);
        ESP_LOGI(TAG, "SPI master continuous TX started");
    }

    /* PWM (LEDC) */
    if (profile->periph_pwm) {
        ledc_timer_config_t timer_cfg = {
            .speed_mode      = LEDC_LOW_SPEED_MODE,
            .duty_resolution = LEDC_TIMER_10_BIT,
            .timer_num       = LEDC_TIMER_0,
            .freq_hz         = CONFIG_BENCH_PWM_FREQ_HZ,
            .clk_cfg         = LEDC_AUTO_CLK,
        };
        ledc_timer_config(&timer_cfg);

        uint32_t duty = (1023 * CONFIG_BENCH_PWM_DUTY_PERCENT) / 100;
        ledc_channel_config_t ch_cfg = {
            .gpio_num   = CONFIG_BENCH_PWM_GPIO,
            .speed_mode = LEDC_LOW_SPEED_MODE,
            .channel    = LEDC_CHANNEL_0,
            .timer_sel  = LEDC_TIMER_0,
            .duty       = duty,
            .hpoint     = 0,
        };
        ledc_channel_config(&ch_cfg);
        s_pwm_inited = true;
        ESP_LOGI(TAG, "PWM on GPIO %d, %d Hz, %d%% duty",
                 CONFIG_BENCH_PWM_GPIO, CONFIG_BENCH_PWM_FREQ_HZ, CONFIG_BENCH_PWM_DUTY_PERCENT);
    }

    /* GPIO toggle */
    if (profile->periph_gpio_toggle) {
        gpio_config_t io_cfg = {
            .pin_bit_mask = 1ULL << CONFIG_BENCH_GPIO_TOGGLE_PIN,
            .mode         = GPIO_MODE_OUTPUT,
        };
        gpio_config(&io_cfg);
        xTaskCreatePinnedToCore(gpio_toggle_task, "gpio_tgl", 2048, NULL,
                                configMAX_PRIORITIES - 1, &s_gpio_task, 0);
        ESP_LOGI(TAG, "GPIO toggle on pin %d started", CONFIG_BENCH_GPIO_TOGGLE_PIN);
    }
}

void bench_periph_stop(void)
{
    s_running = false;
    vTaskDelay(pdMS_TO_TICKS(50));

    if (s_uart_task) {
        uart_driver_delete(CONFIG_BENCH_UART_PORT_NUM);
        s_uart_task = NULL;
    }
    if (s_adc_task) {
        if (s_adc_handle) {
            adc_oneshot_del_unit(s_adc_handle);
            s_adc_handle = NULL;
        }
        s_adc_task = NULL;
    }
    if (s_spi_task) {
        spi_bus_remove_device(s_spi_dev);
        spi_bus_free(SPI2_HOST);
        s_spi_dev = NULL;
        s_spi_task = NULL;
    }
    if (s_pwm_inited) {
        ledc_stop(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
        s_pwm_inited = false;
    }
    s_gpio_task = NULL;
}
