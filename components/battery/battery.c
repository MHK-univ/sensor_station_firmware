#include "battery.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define SAMPLES 16
static adc_oneshot_unit_handle_t s_adc;
static adc_cali_handle_t s_cali;
static adc_channel_t s_ch;

esp_err_t battery_init(int adc_channel)
{
    s_ch = (adc_channel_t)adc_channel;
    adc_oneshot_unit_init_cfg_t uc = { .unit_id = ADC_UNIT_1 };
    esp_err_t err = adc_oneshot_new_unit(&uc, &s_adc);
    if (err != ESP_OK) return err;
    adc_oneshot_chan_cfg_t cc = { .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_DEFAULT };
    if ((err = adc_oneshot_config_channel(s_adc, s_ch, &cc)) != ESP_OK) return err;
    adc_cali_curve_fitting_config_t kc = {
        .unit_id = ADC_UNIT_1, .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    return adc_cali_create_scheme_curve_fitting(&kc, &s_cali);
}

static int vbat_to_pct(float v)
{
    static const float tv[] = {3.30f, 3.50f, 3.60f, 3.70f, 3.80f, 3.90f, 4.00f, 4.10f, 4.20f};
    static const int   tp[] = {0, 5, 15, 30, 50, 65, 80, 90, 100};
    if (v <= tv[0]) return 0;
    if (v >= tv[8]) return 100;
    for (int i = 0; i < 8; i++)
        if (v < tv[i + 1])
            return tp[i] + (int)((tp[i + 1] - tp[i]) * (v - tv[i]) / (tv[i + 1] - tv[i]));
    return 100;
}

esp_err_t battery_read(float *volt, int *percent)
{
    int sum = 0, raw, mv;
    for (int i = 0; i < SAMPLES; i++) {
        esp_err_t err = adc_oneshot_read(s_adc, s_ch, &raw);
        if (err != ESP_OK) return err;
        adc_cali_raw_to_voltage(s_cali, raw, &mv);
        sum += mv;
        vTaskDelay(pdMS_TO_TICKS(2));
    }
    *volt = (sum / (float)SAMPLES) * 2.0f / 1000.0f;   // 분압비 보정
    *percent = vbat_to_pct(*volt);
    return ESP_OK;
}
