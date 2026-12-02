#include "env_control.h"
#include "sensor_hub.h"
#include "servo_flower.h"
#include "status_led.h"
#include <math.h>
#include "display_ili9341.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// 임계값 (추후 Kconfig/NVS로 이동 예정)
#define CO2_OPEN_FULL   600     // 이하: 완전 열림
#define CO2_CLOSE_FULL  1500    // 이상: 완전 닫힘
#define CO2_GREEN       800
#define CO2_RED         1200

static volatile air_level_t s_level = AIR_GOOD;

#define LOOP_MS        50
#define EVAL_MS        2000    // 2초마다만 판단
#define LV_HYST        50      // 단계 경계 히스테리시스(ppm)

static air_level_t next_level(float c, air_level_t cur)
{
    int g = CO2_GREEN, r = CO2_RED;
    if (cur >= AIR_NORMAL) g -= LV_HYST;
    if (cur == AIR_BAD)    r -= LV_HYST;
    return c < g ? AIR_GOOD : c < r ? AIR_NORMAL : AIR_BAD;
}

air_level_t env_control_level(void) { return s_level; }

static void apply_level(air_level_t lv)
{
    switch (lv) {
    case AIR_GOOD:   status_led_set(0, 1, 0); display_ili9341_fill(LCD_RGB565(0, 200, 0));   break;
    case AIR_NORMAL: status_led_set(1, 1, 0); display_ili9341_fill(LCD_RGB565(230, 200, 0)); break;
    default:         status_led_set(1, 0, 0); display_ili9341_fill(LCD_RGB565(220, 0, 0));   break;
    }
}

static void control_task(void *arg)
{
    float ema = -1;
    int elapsed = EVAL_MS;
    air_level_t last = (air_level_t)-1;
    while (1) {
        if ((elapsed += LOOP_MS) >= EVAL_MS) {
            elapsed = 0;
            sensor_data_t d; sensor_hub_get(&d);
            if (d.co2 > 0) {
                ema = ema < 0 ? d.co2 : ema * 0.8f + d.co2 * 0.2f;   // 저역통과
                air_level_t lv = next_level(ema, last == (air_level_t)-1 ? AIR_GOOD : last);
                if (lv != last) { apply_level(lv); last = lv; s_level = lv; }
                float r = (CO2_CLOSE_FULL - ema) / (CO2_CLOSE_FULL - CO2_OPEN_FULL);
                servo_flower_set_target(roundf(r * 10) / 10);        // 10% 단위
            }
        }
        servo_flower_step();
        vTaskDelay(pdMS_TO_TICKS(LOOP_MS));
    }
}

esp_err_t env_control_start(void)
{
    xTaskCreate(control_task, "control", 3072, NULL, 5, NULL);
    return ESP_OK;
}
