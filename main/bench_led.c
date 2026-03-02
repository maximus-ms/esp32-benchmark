#include "bench_led.h"
#include "driver/gpio.h"

#ifdef CONFIG_BENCH_LED_INVERTED
#define LED_ON  0
#define LED_OFF 1
#else
#define LED_ON  1
#define LED_OFF 0
#endif

static bool s_led_on;

void bench_led_start(const bench_profile_t *profile)
{
    if (!profile->led_on) return;
    gpio_set_level(CONFIG_BENCH_LED_GPIO, LED_ON);
    s_led_on = true;
}

void bench_led_stop(void)
{
    if (s_led_on) {
        gpio_set_level(CONFIG_BENCH_LED_GPIO, LED_OFF);
        s_led_on = false;
    }
}
