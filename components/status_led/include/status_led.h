#pragma once
#include "esp_err.h"

esp_err_t status_led_init(int r_pin, int g_pin, int b_pin, int active_level);
void status_led_set(int r, int g, int b);   // 각 0/1
