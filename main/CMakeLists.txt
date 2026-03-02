set(srcs
    "main.c"
    "bench_list.c"
    "bench_wifi.c"
    "bench_cpu.c"
    "bench_memory.c"
    "bench_periph.c"
    "bench_crypto.c"
    "bench_sleep.c"
    "bench_led.c"
    "button.c"
    "indicator.c"
)

set(requires
    driver
    esp_adc
    esp_timer
    nvs_flash
    esp_pm
    mbedtls
    spi_flash
)

if(CONFIG_SOC_WIFI_SUPPORTED)
    list(APPEND requires esp_wifi)
endif()

if(CONFIG_BT_ENABLED)
    list(APPEND srcs "bench_bt.c")
endif()

list(APPEND requires bt)

idf_component_register(
    SRCS ${srcs}
    INCLUDE_DIRS "."
    REQUIRES ${requires}
)
