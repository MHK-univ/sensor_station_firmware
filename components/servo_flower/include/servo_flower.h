#pragma once
#include "esp_err.h"
#include <stdbool.h>

bool servo_flower_is_busy(void);
/** 꽃(서보) 초기화: 닫힘 각도에서 시작 */
esp_err_t servo_flower_init(int gpio, int close_deg, int open_deg);
/** 0.0(닫힘) ~ 1.0(열림) 목표 개폐율 지정 — 내부에서 천천히 이동 */
void servo_flower_set_target(float open_ratio);
/** 현재 각도 */
int  servo_flower_get_angle(void);
/** 이동 1스텝 진행 (주기적으로 호출) */
void servo_flower_step(void);
