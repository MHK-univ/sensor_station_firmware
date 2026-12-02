#include "bme280.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define BME_ADDR 0x76

static i2c_master_dev_handle_t s_dev;
static uint16_t T1, P1; static int16_t T2, T3;
static int16_t P2, P3, P4, P5, P6, P7, P8, P9;
static uint8_t H1, H3; static int16_t H2, H4, H5; static int8_t H6;

static esp_err_t reg_w(uint8_t reg, uint8_t val)
{
    uint8_t b[2] = {reg, val};
    return i2c_master_transmit(s_dev, b, 2, 100);
}
static esp_err_t reg_r(uint8_t reg, uint8_t *d, size_t n)
{
    return i2c_master_transmit_receive(s_dev, &reg, 1, d, n, 100);
}

esp_err_t bme280_init(i2c_master_bus_handle_t bus)
{
    i2c_device_config_t dc = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = BME_ADDR,
        .scl_speed_hz = 100000,
    };
    esp_err_t err = i2c_master_bus_add_device(bus, &dc, &s_dev);
    if (err != ESP_OK) return err;

    uint8_t c[26], e[7];
    reg_w(0xE0, 0xB6);                       // 소프트 리셋
    vTaskDelay(pdMS_TO_TICKS(10));
    if ((err = reg_r(0x88, c, 26)) != ESP_OK) return err;
    if ((err = reg_r(0xE1, e, 7)) != ESP_OK) return err;
    T1 = c[0] | (c[1] << 8);   T2 = c[2] | (c[3] << 8);   T3 = c[4] | (c[5] << 8);
    P1 = c[6] | (c[7] << 8);   P2 = c[8] | (c[9] << 8);   P3 = c[10] | (c[11] << 8);
    P4 = c[12] | (c[13] << 8); P5 = c[14] | (c[15] << 8); P6 = c[16] | (c[17] << 8);
    P7 = c[18] | (c[19] << 8); P8 = c[20] | (c[21] << 8); P9 = c[22] | (c[23] << 8);
    H1 = c[25];
    H2 = e[0] | (e[1] << 8);
    H3 = e[2];
    H4 = ((int8_t)e[3] << 4) | (e[4] & 0x0F);
    H5 = ((int8_t)e[5] << 4) | (e[4] >> 4);
    H6 = (int8_t)e[6];
    reg_w(0xF2, 0x01);                       // 습도 ON (F4보다 먼저)
    return reg_w(0xF4, 0x27);                // 온도/기압 ON + 연속 측정
}

esp_err_t bme280_read(float *temp_c, float *hum_pct, float *press_hpa)
{
    uint8_t d[8];
    esp_err_t err = reg_r(0xF7, d, 8);
    if (err != ESP_OK) return err;
    int32_t adc_P = ((int32_t)d[0] << 12) | (d[1] << 4) | (d[2] >> 4);
    int32_t adc_T = ((int32_t)d[3] << 12) | (d[4] << 4) | (d[5] >> 4);
    int32_t adc_H = (d[6] << 8) | d[7];

    double v1 = (adc_T / 16384.0 - T1 / 1024.0) * T2;
    double v2 = (adc_T / 131072.0 - T1 / 8192.0);
    v2 = v2 * v2 * T3;
    double t_fine = v1 + v2;
    *temp_c = t_fine / 5120.0;

    v1 = t_fine / 2.0 - 64000.0;
    v2 = v1 * v1 * P6 / 32768.0;
    v2 = v2 + v1 * P5 * 2.0;
    v2 = v2 / 4.0 + P4 * 65536.0;
    v1 = (P3 * v1 * v1 / 524288.0 + P2 * v1) / 524288.0;
    v1 = (1.0 + v1 / 32768.0) * P1;
    double p = 0;
    if (v1 != 0) {
        p = 1048576.0 - adc_P;
        p = (p - v2 / 4096.0) * 6250.0 / v1;
        v1 = P9 * p * p / 2147483648.0;
        v2 = p * P8 / 32768.0;
        p = p + (v1 + v2 + P7) / 16.0;
    }
    *press_hpa = p / 100.0;

    double h = t_fine - 76800.0;
    h = (adc_H - (H4 * 64.0 + H5 / 16384.0 * h)) *
        (H2 / 65536.0 * (1.0 + H6 / 67108864.0 * h * (1.0 + H3 / 67108864.0 * h)));
    h = h * (1.0 - H1 * h / 524288.0);
    if (h > 100.0) h = 100.0;
    if (h < 0.0) h = 0.0;
    *hum_pct = h;
    return ESP_OK;
}
