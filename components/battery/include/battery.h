#pragma once
#include "esp_err.h"

esp_err_t battery_init(int adc_channel);
esp_err_t battery_read(float *volt, int *percent);
