#include "pm2009.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define PM2009_ADDR 0x28
static i2c_master_dev_handle_t s_dev;

esp_err_t pm2009_init(i2c_master_bus_handle_t bus)
{
    i2c_device_config_t dc = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = PM2009_ADDR,
        .scl_speed_hz = 50000,
    };
    return i2c_master_bus_add_device(bus, &dc, &s_dev);
}

esp_err_t pm2009_read(int *pm1, int *pm25, int *pm10)
{
    for (int n = 0; n < 3; n++) {
        uint8_t rx[32], cs = 0;
        if (i2c_master_receive(s_dev, rx, 32, 300) == ESP_OK) {
            for (int i = 0; i < 31; i++) cs ^= rx[i];
            if (rx[0] == 0x16 && cs == rx[31]) {
                *pm1  = rx[7]  * 256 + rx[8];
                *pm25 = rx[9]  * 256 + rx[10];
                *pm10 = rx[11] * 256 + rx[12];
                return ESP_OK;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(200));
    }
    return ESP_FAIL;
}
