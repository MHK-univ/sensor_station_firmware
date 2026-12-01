#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include "driver/i2c_master.h"
#include "driver/uart.h"
#include "driver/ledc.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_wifi.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"

// ===== 설정 =====
#define SDA_PIN 9
#define SCL_PIN 10
#define SERVO_PIN 4
#define LED_R 5
#define LED_G 6
#define LED_B 7
#define LED_ON 1                 // 공통 애노드면 0
#define CLOSE_ANGLE 15
#define OPEN_ANGLE  77
#define CO2_LOW   600            // 이하: 완전 열림
#define CO2_HIGH  1500           // 이상: 완전 닫힘
#define CO2_GREEN 800
#define CO2_RED   1200
#define WIFI_SSID "SensorStation"
#define WIFI_PASS "12345678"
#define BAT_CH ADC_CHANNEL_2   // GPIO3

// ===== 공유 데이터 =====
static volatile int   co2 = 0;
static volatile int   pm1 = 0, pm25 = 0, pm10 = 0;
static volatile float temp = 0, hum = 0, press = 0, hcho = 0;
static volatile int   angle = CLOSE_ANGLE;
static volatile int   level_state = 0;   // 0 초록, 1 노랑, 2 빨강

static i2c_master_bus_handle_t bus;
static i2c_master_dev_handle_t d_bme, d_pm, d_co2;

static volatile float bat_v = 0;
static volatile int   bat_pct = 0;
static adc_oneshot_unit_handle_t adc;
static adc_cali_handle_t cali;

// ===== 서보 / LED =====
static void servo_write(int a)
{
    uint32_t us = 500 + (2500 - 500) * a / 180;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, us * 16384 / 20000);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    angle = a;
}

static void led_set(int r, int g, int b)
{
    gpio_set_level(LED_R, r ? LED_ON : !LED_ON);
    gpio_set_level(LED_G, g ? LED_ON : !LED_ON);
    gpio_set_level(LED_B, b ? LED_ON : !LED_ON);
}

static void hw_init(void)
{
    ledc_timer_config_t t = {
        .speed_mode = LEDC_LOW_SPEED_MODE, .timer_num = LEDC_TIMER_0,
        .duty_resolution = LEDC_TIMER_14_BIT, .freq_hz = 50, .clk_cfg = LEDC_AUTO_CLK,
    };
    ledc_timer_config(&t);
    ledc_channel_config_t c = {
        .gpio_num = SERVO_PIN, .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0, .timer_sel = LEDC_TIMER_0, .duty = 0,
    };
    ledc_channel_config(&c);
    servo_write(CLOSE_ANGLE);            // 전원 끌 때 15°였으므로 그대로 시작

    gpio_config_t g = {
        .pin_bit_mask = (1ULL << LED_R) | (1ULL << LED_G) | (1ULL << LED_B),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&g);
    led_set(0, 0, 0);
    
    adc_oneshot_unit_init_cfg_t uc = { .unit_id = ADC_UNIT_1 };
    adc_oneshot_new_unit(&uc, &adc);
    adc_oneshot_chan_cfg_t cc = { .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_DEFAULT };
    adc_oneshot_config_channel(adc, BAT_CH, &cc);
    adc_cali_curve_fitting_config_t kc = {
        .unit_id = ADC_UNIT_1, .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    adc_cali_create_scheme_curve_fitting(&kc, &cali);
}

// CO2에 따라 LED 색 + 꽃 각도(천천히 1°씩) 제어
static void control_task(void *arg)
{
    while (1) {
        int c = co2;
        if (c > 0) {
            if (c < CO2_GREEN)      { led_set(0, 1, 0); level_state = 0; }
            else if (c < CO2_RED)   { led_set(1, 1, 0); level_state = 1; }
            else                    { led_set(1, 0, 0); level_state = 2; }

            float lv = (float)(CO2_HIGH - c) / (CO2_HIGH - CO2_LOW);  // 1=열림, 0=닫힘
            if (lv < 0) lv = 0;
            if (lv > 1) lv = 1;
            int target = CLOSE_ANGLE + (int)((OPEN_ANGLE - CLOSE_ANGLE) * lv);

            if (abs(target - angle) >= 2)
                servo_write(angle + (target > angle ? 1 : -1));
        }
        vTaskDelay(pdMS_TO_TICKS(100));      // 1°/100ms
    }
}

// ===== BME280 =====
static uint16_t T1, P1; static int16_t T2, T3;
static int16_t P2, P3, P4, P5, P6, P7, P8, P9;
static uint8_t H1, H3; static int16_t H2, H4, H5; static int8_t H6;

static void bme_w(uint8_t reg, uint8_t val)
{
    uint8_t b[2] = {reg, val};
    i2c_master_transmit(d_bme, b, 2, 100);
}
static void bme_r(uint8_t reg, uint8_t *d, size_t n)
{
    i2c_master_transmit_receive(d_bme, &reg, 1, d, n, 100);
}
static void bme_init(void)
{
    uint8_t c[26], e[7];
    bme_w(0xE0, 0xB6);
    vTaskDelay(pdMS_TO_TICKS(10));
    bme_r(0x88, c, 26);
    bme_r(0xE1, e, 7);
    T1 = c[0] | (c[1] << 8);  T2 = c[2] | (c[3] << 8);  T3 = c[4] | (c[5] << 8);
    P1 = c[6] | (c[7] << 8);  P2 = c[8] | (c[9] << 8);  P3 = c[10] | (c[11] << 8);
    P4 = c[12] | (c[13] << 8); P5 = c[14] | (c[15] << 8); P6 = c[16] | (c[17] << 8);
    P7 = c[18] | (c[19] << 8); P8 = c[20] | (c[21] << 8); P9 = c[22] | (c[23] << 8);
    H1 = c[25];
    H2 = e[0] | (e[1] << 8);
    H3 = e[2];
    H4 = ((int8_t)e[3] << 4) | (e[4] & 0x0F);
    H5 = ((int8_t)e[5] << 4) | (e[4] >> 4);
    H6 = (int8_t)e[6];
    bme_w(0xF2, 0x01);
    bme_w(0xF4, 0x27);
}
static void bme_read(void)
{
    uint8_t d[8];
    bme_r(0xF7, d, 8);
    int32_t adc_P = ((int32_t)d[0] << 12) | (d[1] << 4) | (d[2] >> 4);
    int32_t adc_T = ((int32_t)d[3] << 12) | (d[4] << 4) | (d[5] >> 4);
    int32_t adc_H = (d[6] << 8) | d[7];

    double v1 = (adc_T / 16384.0 - T1 / 1024.0) * T2;
    double v2 = (adc_T / 131072.0 - T1 / 8192.0);
    v2 = v2 * v2 * T3;
    double t_fine = v1 + v2;
    temp = t_fine / 5120.0;

    v1 = t_fine / 2.0 - 64000.0;
    v2 = v1 * v1 * P6 / 32768.0;
    v2 = v2 + v1 * P5 * 2.0;
    v2 = v2 / 4.0 + P4 * 65536.0;
    v1 = (P3 * v1 * v1 / 524288.0 + P2 * v1) / 524288.0;
    v1 = (1.0 + v1 / 32768.0) * P1;
    double p = 0;
    if (v1 != 0) {
        p = 1048576.0 - adc_P;
        p = (p - v2 / 4096.0) * 6250.0 / v1;
        v1 = P9 * p * p / 2147483648.0;
        v2 = p * P8 / 32768.0;
        p = p + (v1 + v2 + P7) / 16.0;
    }
    press = p / 100.0;

    double h = t_fine - 76800.0;
    h = (adc_H - (H4 * 64.0 + H5 / 16384.0 * h)) *
        (H2 / 65536.0 * (1.0 + H6 / 67108864.0 * h * (1.0 + H3 / 67108864.0 * h)));
    h = h * (1.0 - H1 * h / 524288.0);
    if (h > 100.0) h = 100.0;
    if (h < 0.0) h = 0.0;
    hum = h;
}

// ===== CM1107 / PM2009 / CB-HCHO =====
static void co2_read(void)
{
    for (int n = 0; n < 3; n++) {
        uint8_t cmd = 0x01, rx[5];
        i2c_master_transmit(d_co2, &cmd, 1, 200);
        vTaskDelay(pdMS_TO_TICKS(100));
        if (i2c_master_receive(d_co2, rx, 5, 200) == ESP_OK &&
            (uint8_t)(0 - (rx[0] + rx[1] + rx[2] + rx[3])) == rx[4]) {
            co2 = rx[1] * 256 + rx[2];
            return;
        }
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}
static void pm_read(void)
{
    for (int n = 0; n < 3; n++) {
        uint8_t rx[32], cs = 0;
        if (i2c_master_receive(d_pm, rx, 32, 300) == ESP_OK) {
            for (int i = 0; i < 31; i++) cs ^= rx[i];
            if (rx[0] == 0x16 && cs == rx[31]) {
                pm1  = rx[7]  * 256 + rx[8];
                pm25 = rx[9]  * 256 + rx[10];
                pm10 = rx[11] * 256 + rx[12];
                return;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}
static void hcho_read(void)
{
    const uint8_t q[4] = {0x11, 0x01, 0x01, 0xED};
    uint8_t rx[16], sum = 0;
    uart_flush_input(UART_NUM_1);
    uart_write_bytes(UART_NUM_1, q, 4);
    if (uart_read_bytes(UART_NUM_1, rx, 16, pdMS_TO_TICKS(500)) != 16) return;
    for (int i = 0; i < 16; i++) sum += rx[i];
    if (rx[0] != 0x16 || sum != 0) return;
    hcho = (rx[3] * 256 + rx[4]) / 1000.0f;
}

static int vbat_to_pct(float v)
{
    static const float tv[] = {3.30f, 3.50f, 3.60f, 3.70f, 3.80f, 3.90f, 4.00f, 4.10f, 4.20f};
    static const int   tp[] = {0,     5,     15,    30,    50,    65,    80,    90,    100};
    if (v <= tv[0]) return 0;
    if (v >= tv[8]) return 100;
    for (int i = 0; i < 8; i++)
        if (v < tv[i + 1])
            return tp[i] + (int)((tp[i + 1] - tp[i]) * (v - tv[i]) / (tv[i + 1] - tv[i]));
    return 100;
}

static void battery_read(void)
{
    int sum = 0, raw, mv;
    for (int i = 0; i < 16; i++) {
        adc_oneshot_read(adc, BAT_CH, &raw);
        adc_cali_raw_to_voltage(cali, raw, &mv);
        sum += mv;
        vTaskDelay(pdMS_TO_TICKS(2));
    }
    bat_v = (sum / 16.0f) * 2.0f / 1000.0f;
    bat_pct = vbat_to_pct(bat_v);
}

static void sensor_task(void *arg)
{
    while (1) {
        co2_read();
        pm_read();
        bme_read();
        hcho_read();
        battery_read();
        printf("CO2:%d PM2.5:%d T:%.1f H:%.1f HCHO:%.3f angle:%d\n",
               co2, pm25, temp, hum, hcho, angle);
        vTaskDelay(pdMS_TO_TICKS(1500));
    }
}

static void sensors_init(void)
{
    i2c_master_bus_config_t bc = {
        .i2c_port = I2C_NUM_0, .sda_io_num = SDA_PIN, .scl_io_num = SCL_PIN,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_new_master_bus(&bc, &bus);

    i2c_device_config_t dc = { .dev_addr_length = I2C_ADDR_BIT_LEN_7 };
    dc.device_address = 0x76; dc.scl_speed_hz = 100000;
    i2c_master_bus_add_device(bus, &dc, &d_bme);
    dc.device_address = 0x28; dc.scl_speed_hz = 50000;
    i2c_master_bus_add_device(bus, &dc, &d_pm);
    dc.device_address = 0x31; dc.scl_speed_hz = 20000;
    i2c_master_bus_add_device(bus, &dc, &d_co2);
    bme_init();

    uart_config_t uc = {
        .baud_rate = 9600, .data_bits = UART_DATA_8_BITS, .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1, .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    uart_driver_install(UART_NUM_1, 256, 0, 0, NULL, 0);
    uart_param_config(UART_NUM_1, &uc);
    uart_set_pin(UART_NUM_1, 43, 44, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
}

// ===== 웹 =====
static const char PAGE[] =
"<!DOCTYPE html><html><head><meta charset='utf-8'>"
"<meta name='viewport' content='width=device-width,initial-scale=1'>"
"<title>Sensor Station</title><style>"
"body{font-family:sans-serif;background:#111;color:#eee;margin:0;padding:16px}"
"h1{font-size:20px}.g{display:grid;grid-template-columns:1fr 1fr;gap:10px}"
".c{background:#222;border-radius:10px;padding:12px}.c b{font-size:24px}"
".s{font-size:12px;color:#aaa}#co2c{grid-column:span 2}</style></head><body>"
"<h1>Sensor Station</h1><div class='g'>"
"<div class='c' id='co2c'><div class='s'>CO2 (ppm)</div><b id='co2'>-</b> <span id='st'></span></div>"
"<div class='c'><div class='s'>온도 (C)</div><b id='t'>-</b></div>"
"<div class='c'><div class='s'>습도 (%)</div><b id='h'>-</b></div>"
"<div class='c'><div class='s'>기압 (hPa)</div><b id='p'>-</b></div>"
"<div class='c'><div class='s'>HCHO (ppm)</div><b id='f'>-</b></div>"
"<div class='c'><div class='s'>PM1.0</div><b id='a'>-</b></div>"
"<div class='c'><div class='s'>PM2.5</div><b id='b'>-</b></div>"
"<div class='c'><div class='s'>PM10</div><b id='d'>-</b></div>"
"<div class='c'><div class='s'>꽃 각도 (deg)</div><b id='ang'>-</b></div>"
"<div class='c'><div class='s'>배터리</div><b id='bp'>-</b>% <span class='s' id='bv'></span></div>"
"</div><script>"
"const col=['#2ecc71','#f1c40f','#e74c3c'],nm=['좋음','보통','나쁨'];"
"async function u(){try{const j=await(await fetch('/data')).json();"
"co2.textContent=j.co2;t.textContent=j.t.toFixed(1);h.textContent=j.h.toFixed(1);"
"p.textContent=j.p.toFixed(1);f.textContent=j.f.toFixed(3);a.textContent=j.pm1;"
"b.textContent=j.pm25;d.textContent=j.pm10;ang.textContent=j.ang;bp.textContent=j.bp;bv.textContent=j.bv.toFixed(2)+'V';"
"st.textContent=nm[j.lv];co2c.style.borderLeft='8px solid '+col[j.lv];}catch(e){}}"
"u();setInterval(u,2000);</script></body></html>";

static esp_err_t root_get(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    return httpd_resp_send(req, PAGE, HTTPD_RESP_USE_STRLEN);
}
static esp_err_t data_get(httpd_req_t *req)
{
    char buf[320];
    snprintf(buf, sizeof(buf),
        "{\"co2\":%d,\"t\":%.2f,\"h\":%.2f,\"p\":%.2f,\"f\":%.3f,"
        "\"pm1\":%d,\"pm25\":%d,\"pm10\":%d,\"ang\":%d,\"lv\":%d,"
        "\"bv\":%.2f,\"bp\":%d}",
        co2, temp, hum, press, hcho, pm1, pm25, pm10, angle, level_state,
        bat_v, bat_pct);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, buf, HTTPD_RESP_USE_STRLEN);
}

static void web_start(void)
{
    nvs_flash_init();
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_ap();
    wifi_init_config_t wc = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&wc);
    wifi_config_t ap = {
        .ap = {
            .ssid = WIFI_SSID, .password = WIFI_PASS,
            .max_connection = 4, .authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    esp_wifi_set_mode(WIFI_MODE_AP);
    esp_wifi_set_config(WIFI_IF_AP, &ap);
    esp_wifi_start();

    httpd_handle_t srv = NULL;
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    httpd_start(&srv, &cfg);
    httpd_uri_t r = { .uri = "/", .method = HTTP_GET, .handler = root_get };
    httpd_uri_t d = { .uri = "/data", .method = HTTP_GET, .handler = data_get };
    httpd_register_uri_handler(srv, &r);
    httpd_register_uri_handler(srv, &d);
}

void app_main(void)
{
    hw_init();
    sensors_init();
    web_start();
    xTaskCreate(sensor_task, "sensor", 4096, NULL, 5, NULL);
    xTaskCreate(control_task, "control", 3072, NULL, 5, NULL);
}