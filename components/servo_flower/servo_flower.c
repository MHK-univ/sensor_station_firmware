#include "servo_flower.h"
#include <stdlib.h>
#include "driver/ledc.h"
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define STEP_MS         80     // 1°당 시간 (느릴수록 피크 전류↓)
#define START_DEADBAND  4      // 목표와 4° 이상 차이날 때만 출발
#define HOLD_MS         400    // 도착 후 PWM 유지 시간
#define SERVO_DETACH    1      // 0이면 PWM 계속 유지

static bool s_moving;
static TickType_t s_last;

static int s_close, s_open, s_angle, s_target;

static void write_angle(int a)
{
    uint32_t us = 500 + (2500 - 500) * a / 180;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, us * 16384 / 20000);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    s_angle = a;
}

esp_err_t servo_flower_init(int gpio, int close_deg, int open_deg)
{
    s_close = close_deg; s_open = open_deg; s_target = close_deg;
    ledc_timer_config_t t = {
        .speed_mode = LEDC_LOW_SPEED_MODE, .timer_num = LEDC_TIMER_0,
        .duty_resolution = LEDC_TIMER_14_BIT, .freq_hz = 50, .clk_cfg = LEDC_AUTO_CLK,
    };
    esp_err_t err = ledc_timer_config(&t);
    if (err != ESP_OK) return err;
    ledc_channel_config_t c = {
        .gpio_num = gpio, .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0, .timer_sel = LEDC_TIMER_0, .duty = 0,
    };
    err = ledc_channel_config(&c);
    if (err == ESP_OK) write_angle(close_deg);
    return err;
}

void servo_flower_set_target(float r)
{
    if (r < 0) r = 0;
    if (r > 1) r = 1;
    s_target = s_close + (int)((s_open - s_close) * r);
}

int servo_flower_get_angle(void) { return s_angle; }

bool servo_flower_is_busy(void)
{
    return s_moving || (xTaskGetTickCount() - s_last < pdMS_TO_TICKS(300));
}

void servo_flower_step(void)
{
    TickType_t now = xTaskGetTickCount();
    int diff = s_target - s_angle;
    if (!s_moving && abs(diff) >= START_DEADBAND) s_moving = true;

    if (s_moving) {
        if (diff == 0) { s_moving = false; s_last = now; }
        else if (now - s_last >= pdMS_TO_TICKS(STEP_MS)) {
            write_angle(s_angle + (diff > 0 ? 1 : -1));
            s_last = now;
        }
    }
#if SERVO_DETACH
    else if (now - s_last >= pdMS_TO_TICKS(HOLD_MS))
        ledc_stop(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);   // 정지 시 전류·소음 제거
#endif
}
