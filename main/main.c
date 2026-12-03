#include "esp_log.h"
#include "board_pins.h"
#include "servo_flower.h"
#include "status_led.h"
#include "display_ili9341.h"
#include "face_eyes.h"
#include "sensor_hub.h"
#include "env_control.h"
#include "wifi_manager.h"
#include "web_server.h"
#include "dev_console.h"
#include "nvs_flash.h"

#define WIFI_SSID "SensorStation"
#define WIFI_PASS "12345678"

static const char *TAG = "main";

void app_main(void)
{
    esp_err_t ne = nvs_flash_init();
    if (ne == ESP_ERR_NVS_NO_FREE_PAGES || ne == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase(); nvs_flash_init();
    }
    int close_deg = 19, open_deg = 80;                // 기본값 (dev 모드 save 값이 있으면 덮어씀)
    servo_flower_load_range(&close_deg, &open_deg);
    servo_flower_init(PIN_SERVO, close_deg, open_deg);
    status_led_init(PIN_LED_R, PIN_LED_G, PIN_LED_B, LED_ACTIVE_LEVEL);
    if (display_ili9341_init() != ESP_OK) ESP_LOGW(TAG, "LCD init 실패 (무시하고 진행)");
    else face_eyes_start();

    ESP_ERROR_CHECK(sensor_hub_start());
    ESP_ERROR_CHECK(env_control_start());
    dev_console_start();

    ESP_ERROR_CHECK(wifi_manager_start_ap(WIFI_SSID, WIFI_PASS));
    ESP_ERROR_CHECK(web_server_start());
}
