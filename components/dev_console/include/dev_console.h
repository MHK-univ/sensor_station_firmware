#pragma once
#include "esp_err.h"

/** 시리얼 터미널 명령 태스크 시작. 모니터에서 "dev" 입력 → 꽃 각도 설정 모드 */
esp_err_t dev_console_start(void);
