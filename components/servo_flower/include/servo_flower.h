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

/* dev 모드: 터미널에서 닫힘/열림 각도 튜닝 */
void servo_flower_set_range(int close_deg, int open_deg);
void servo_flower_get_range(int *close_deg, int *open_deg);
void servo_flower_set_manual(bool on);      // true면 자동 제어 무시 + PWM 유지
bool servo_flower_is_manual(void);
void servo_flower_goto(int deg);            // manual 모드에서 절대 각도로 이동
esp_err_t servo_flower_save_range(void);    // NVS 저장
esp_err_t servo_flower_load_range(int *close_deg, int *open_deg);  // 저장값 없으면 에러
