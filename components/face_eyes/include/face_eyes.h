#pragma once
#include "esp_err.h"

/** 눈 애니메이션 태스크 시작 (display_ili9341_init 이후 호출) */
esp_err_t face_eyes_start(void);
/** 공기질 단계: 0=좋음(웃는 눈) 1=보통(졸린 눈) 2=나쁨(찡그림+마스크) */
void face_eyes_set_level(int level);
