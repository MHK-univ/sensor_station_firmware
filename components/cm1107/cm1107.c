#include "cm1107.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define CM1107_ADDR 0x31
static i2c_master_dev_handle_t s_dev;

esp_err_t cm1107_init(i2c_master_bus_handle_t bus)
{
    i2c_device_config_t dc = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = CM1107_ADDR,
        .scl_speed_hz = 20000,               // 데이터시트상 저속 필요
    };
    return i2c_master_bus_add_device(bus, &dc, &s_dev);
}

esp_err_t cm1107_read(int *co2_ppm)
{
    for (int n = 0; n < 3; n++) {
        uint8_t cmd = 0x01, rx[5];
        i2c_master_transmit(s_dev, &cmd, 1, 200);
        vTaskDelay(pdMS_TO_TICKS(100));
       if (i2c_master_receive(s_dev, rx, 5, 200) == ESP_OK && rx[0] == 0x01 &&
        (uint8_t)(0 - (rx[0] + rx[1] + rx[2] + rx[3])) == rx[4] &&
        (rx[1] * 256 + rx[2]) > 0) {
            *co2_ppm = rx[1] * 256 + rx[2];
            return ESP_OK;
        }
        vTaskDelay(pdMS_TO_TICKS(200));
    }
    return ESP_FAIL;
}
