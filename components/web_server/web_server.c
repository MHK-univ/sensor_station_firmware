#include "web_server.h"
#include <stdio.h>
#include "esp_http_server.h"
#include "sensor_hub.h"
#include "servo_flower.h"
#include "env_control.h"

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
    sensor_data_t d;
    sensor_hub_get(&d);
    char buf[320];
    snprintf(buf, sizeof(buf),
        "{\"co2\":%d,\"t\":%.2f,\"h\":%.2f,\"p\":%.2f,\"f\":%.3f,"
        "\"pm1\":%d,\"pm25\":%d,\"pm10\":%d,\"ang\":%d,\"lv\":%d,"
        "\"bv\":%.2f,\"bp\":%d}",
        d.co2, d.temp, d.hum, d.press, d.hcho, d.pm1, d.pm25, d.pm10,
        servo_flower_get_angle(), (int)env_control_level(), d.bat_v, d.bat_pct);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, buf, HTTPD_RESP_USE_STRLEN);
}

esp_err_t web_server_start(void)
{
    httpd_handle_t srv = NULL;
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    esp_err_t err = httpd_start(&srv, &cfg);
    if (err != ESP_OK) return err;
    httpd_uri_t r = { .uri = "/",     .method = HTTP_GET, .handler = root_get };
    httpd_uri_t d = { .uri = "/data", .method = HTTP_GET, .handler = data_get };
    httpd_register_uri_handler(srv, &r);
    return httpd_register_uri_handler(srv, &d);
}
