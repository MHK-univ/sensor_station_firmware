#pragma once
#include "esp_err.h"

esp_err_t cb_hcho_init(int uart_port, int tx_pin, int rx_pin);
esp_err_t cb_hcho_read(float *hcho_ppm);
