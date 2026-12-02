#include "cb_hcho.h"
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static int s_port = -1;

esp_err_t cb_hcho_init(int uart_port, int tx_pin, int rx_pin)
{
    uart_config_t cfg = {
        .baud_rate = 9600, .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE, .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE, .source_clk = UART_SCLK_DEFAULT,
    };
    esp_err_t err = uart_driver_install(uart_port, 256, 0, 0, NULL, 0);
    if (err != ESP_OK) return err;
    if ((err = uart_param_config(uart_port, &cfg)) != ESP_OK) return err;
    err = uart_set_pin(uart_port, tx_pin, rx_pin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    if (err == ESP_OK) s_port = uart_port;
    return err;
}

esp_err_t cb_hcho_read(float *hcho_ppm)
{
    if (s_port < 0) return ESP_ERR_INVALID_STATE;
    const uint8_t q[4] = {0x11, 0x01, 0x01, 0xED};
    uint8_t rx[16], sum = 0;
    uart_flush_input(s_port);
    uart_write_bytes(s_port, q, 4);
    if (uart_read_bytes(s_port, rx, 16, pdMS_TO_TICKS(500)) != 16) return ESP_ERR_TIMEOUT;
    for (int i = 0; i < 16; i++) sum += rx[i];
    if (rx[0] != 0x16 || sum != 0) return ESP_ERR_INVALID_CRC;
    *hcho_ppm = (rx[3] * 256 + rx[4]) / 1000.0f;
    return ESP_OK;
}
