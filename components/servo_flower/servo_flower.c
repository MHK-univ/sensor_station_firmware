#include "servo_flower.h"
#include <stdlib.h>
#include "driver/ledc.h"
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"

#define STEP_MS         80     // 1°당 시간 (느릴수록 피크 전류↓)
#define STEP_MS_MANUAL  15     // dev 모드 이동 속도
#define START_DEADBAND  4      // 목표와 4° 이상 차이날 때만 출발
#define HOLD_MS         400    // 도착 후 PWM 유지 시간
#define SERVO_DETACH    1      // 0이면 PWM 계속 유지

static bool s_moving;
static TickType_t s_last;

static int s_close, s_open, s_angle, s_target;
static bool s_manual;

static void write_angle(int a)
{
    if (a < 0) a = 0;
    if (a > 180) a = 180;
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
    if (s_manual) return;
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
    int db = s_manual ? 1 : START_DEADBAND;
    if (!s_moving && abs(diff) >= db) s_moving = true;

    if (s_moving) {
        if (diff == 0) { s_moving = false; s_last = now; }
        else if (now - s_last >= pdMS_TO_TICKS(s_manual ? STEP_MS_MANUAL : STEP_MS)) {
            write_angle(s_angle + (diff > 0 ? 1 : -1));
            s_last = now;
        }
    }
#if SERVO_DETACH
    else if (!s_manual && now - s_last >= pdMS_TO_TICKS(HOLD_MS))
        ledc_stop(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);   // 정지 시 전류·소음 제거
#endif
}

/* ---------- dev 모드 / 각도 설정 ---------- */
#define NVS_NS "flower"

void servo_flower_set_range(int close_deg, int open_deg)
{
    if (close_deg < 0) close_deg = 0;
    if (close_deg > 180) close_deg = 180;
    if (open_deg < 0) open_deg = 0;
    if (open_deg > 180) open_deg = 180;
    s_close = close_deg; s_open = open_deg;
}

void servo_flower_get_range(int *close_deg, int *open_deg)
{
    if (close_deg) *close_deg = s_close;
    if (open_deg)  *open_deg  = s_open;
}

void servo_flower_set_manual(bool on)
{
    s_manual = on;
    if (on) { s_target = s_angle; write_angle(s_angle); }   // PWM 재개 → 토크 유지
}

bool servo_flower_is_manual(void) { return s_manual; }

void servo_flower_goto(int deg)
{
    if (deg < 0) deg = 0;
    if (deg > 180) deg = 180;
    s_target = deg;
}

esp_err_t servo_flower_save_range(void)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err != ESP_OK) return err;
    nvs_set_i32(h, "close", s_close);
    nvs_set_i32(h, "open", s_open);
    err = nvs_commit(h);
    nvs_close(h);
    return err;
}

esp_err_t servo_flower_load_range(int *close_deg, int *open_deg)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READONLY, &h);
    if (err != ESP_OK) return err;
    int32_t c, o;
    if (nvs_get_i32(h, "close", &c) == ESP_OK && nvs_get_i32(h, "open", &o) == ESP_OK) {
        *close_deg = c; *open_deg = o;
    } else err = ESP_ERR_NOT_FOUND;
    nvs_close(h);
    return err;
}
