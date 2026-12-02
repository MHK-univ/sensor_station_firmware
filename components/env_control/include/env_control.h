#pragma once
#include "esp_err.h"

typedef enum { AIR_GOOD = 0, AIR_NORMAL = 1, AIR_BAD = 2 } air_level_t;

/** CO2 기반으로 LED·꽃(서보)·LCD를 갱신하는 제어 태스크 시작 */
esp_err_t env_control_start(void);
air_level_t env_control_level(void);
