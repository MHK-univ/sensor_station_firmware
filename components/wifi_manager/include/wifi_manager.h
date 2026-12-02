#pragma once
#include "esp_err.h"

/** SoftAP 모드 시작 (스마트폰이 직접 접속) */
esp_err_t wifi_manager_start_ap(const char *ssid, const char *pass);
// TODO: wifi_manager_start_sta() — 공유기 연결(모니터링 플랫폼 전송용)
