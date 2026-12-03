#include "sensor_hub.h"
#include <stdio.h>
#include "board_pins.h"
#include "bme280.h"
#include "cm1107.h"
#include "pm2009.h"
#include "cb_hcho.h"
#include "battery.h"
#include "servo_flower.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

#define PERIOD_MS 1500

static sensor_data_t s_data;
static SemaphoreHandle_t s_lock;

void sensor_hub_get(sensor_data_t *out)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    *out = s_data;
    xSemaphoreGive(s_lock);
}

static void sensor_task(void *arg)
{
    while (1) {
        sensor_data_t d;
        sensor_hub_get(&d);              // 읽기 실패 시 이전 값 유지

        cm1107_read(&d.co2);
        pm2009_read(&d.pm1, &d.pm25, &d.pm10);
        bme280_read(&d.temp, &d.hum, &d.press);
        cb_hcho_read(&d.hcho);
        if (!servo_flower_is_busy()) battery_read(&d.bat_v, &d.bat_pct); 

        xSemaphoreTake(s_lock, portMAX_DELAY);
        s_data = d;
        xSemaphoreGive(s_lock);

        if (!servo_flower_is_manual())
        printf("CO2:%d PM2.5:%d T:%.1f H:%.1f HCHO:%.3f BAT:%.2fV(%d%%) FLOWER:%ddeg\n\n",
               d.co2, d.pm25, d.temp, d.hum, d.hcho, d.bat_v, d.bat_pct, servo_flower_get_angle());
        vTaskDelay(pdMS_TO_TICKS(PERIOD_MS));
    }
}

esp_err_t sensor_hub_start(void)
{
    s_lock = xSemaphoreCreateMutex();

    i2c_master_bus_config_t bc = {
        .i2c_port = I2C_NUM_0, .sda_io_num = PIN_I2C_SDA, .scl_io_num = PIN_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus;
    esp_err_t err = i2c_new_master_bus(&bc, &bus);
    if (err != ESP_OK) return err;

    bme280_init(bus);
    pm2009_init(bus);
    cm1107_init(bus);
    cb_hcho_init(HCHO_UART_PORT, PIN_HCHO_TX, PIN_HCHO_RX);
    battery_init(BAT_ADC_CHANNEL);

    xTaskCreate(sensor_task, "sensor", 4096, NULL, 5, NULL);
    return ESP_OK;
}
