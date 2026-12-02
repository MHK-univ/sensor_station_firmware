#pragma once
#include "esp_err.h"

typedef struct {
    int   co2;                  // ppm
    int   pm1, pm25, pm10;      // ug/m3
    float temp, hum, press;     // C, %, hPa
    float hcho;                 // ppm
    float bat_v;                // V
    int   bat_pct;              // %
} sensor_data_t;

/** I2C/UART/ADC 초기화 + 주기적 측정 태스크 시작 */
esp_err_t sensor_hub_start(void);
/** 최신 측정값 복사본 (스레드 안전) */
void sensor_hub_get(sensor_data_t *out);
