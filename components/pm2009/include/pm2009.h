#pragma once
#include "esp_err.h"
#include "driver/i2c_master.h"

esp_err_t pm2009_init(i2c_master_bus_handle_t bus);
esp_err_t pm2009_read(int *pm1, int *pm25, int *pm10);
