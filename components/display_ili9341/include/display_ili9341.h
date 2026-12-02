#pragma once
#include <stdint.h>
#include "esp_err.h"

#define LCD_RGB565(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

esp_err_t display_ili9341_init(void);
/** 화면 전체를 단색으로 채움 (초기화 전이면 ESP_ERR_INVALID_STATE) */
esp_err_t display_ili9341_fill(uint16_t rgb565);
// TODO: 텍스트/게이지 표시는 LVGL 도입 시 여기에 추가
