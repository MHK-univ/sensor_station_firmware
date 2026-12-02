#include "status_led.h"
#include "driver/gpio.h"

static int s_r, s_g, s_b, s_on;

esp_err_t status_led_init(int r, int g, int b, int active_level)
{
    s_r = r; s_g = g; s_b = b; s_on = active_level;
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << r) | (1ULL << g) | (1ULL << b),
        .mode = GPIO_MODE_OUTPUT,
    };
    esp_err_t err = gpio_config(&cfg);
    status_led_set(0, 0, 0);
    return err;
}

void status_led_set(int r, int g, int b)
{
    gpio_set_level(s_r, r ? s_on : !s_on);
    gpio_set_level(s_g, g ? s_on : !s_on);
    gpio_set_level(s_b, b ? s_on : !s_on);
}
