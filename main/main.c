#include "esp_log.h"
#include "board_pins.h"
#include "servo_flower.h"
#include "status_led.h"
#include "display_ili9341.h"
#include "sensor_hub.h"
#include "env_control.h"
#include "wifi_manager.h"
#include "web_server.h"

#define WIFI_SSID "SensorStation"
#define WIFI_PASS "12345678"

static const char *TAG = "main";

void app_main(void)
{
    servo_flower_init(PIN_SERVO, 19, 80);             // 닫힘 19° / 열림 80°
    status_led_init(PIN_LED_R, PIN_LED_G, PIN_LED_B, LED_ACTIVE_LEVEL);
    if (display_ili9341_init() != ESP_OK) ESP_LOGW(TAG, "LCD init 실패 (무시하고 진행)");

    ESP_ERROR_CHECK(sensor_hub_start());
    ESP_ERROR_CHECK(env_control_start());

    ESP_ERROR_CHECK(wifi_manager_start_ap(WIFI_SSID, WIFI_PASS));
    ESP_ERROR_CHECK(web_server_start());
}
