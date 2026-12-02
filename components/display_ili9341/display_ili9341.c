#include "display_ili9341.h"
#include "board_pins.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_ili9341.h"

#define LCD_HOST SPI2_HOST
#define BL_PCT 30

static esp_lcd_panel_handle_t s_panel;

esp_err_t display_ili9341_init(void)
{
    spi_bus_config_t bus = {
        .mosi_io_num = PIN_LCD_MOSI, .miso_io_num = -1, .sclk_io_num = PIN_LCD_SCLK,
        .quadwp_io_num = -1, .quadhd_io_num = -1,
        .max_transfer_sz = LCD_WIDTH * 2 * 2,
    };
    esp_err_t err = spi_bus_initialize(LCD_HOST, &bus, SPI_DMA_CH_AUTO);
    if (err != ESP_OK) return err;

    esp_lcd_panel_io_handle_t io;
    esp_lcd_panel_io_spi_config_t io_cfg = {
        .dc_gpio_num = PIN_LCD_DC, .cs_gpio_num = PIN_LCD_CS,
        .pclk_hz = 20 * 1000 * 1000, .lcd_cmd_bits = 8, .lcd_param_bits = 8,
        .spi_mode = 0, .trans_queue_depth = 10,
    };
    err = esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_cfg, &io);
    if (err != ESP_OK) return err;

    esp_lcd_panel_dev_config_t pc = {
        .reset_gpio_num = PIN_LCD_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
        .bits_per_pixel = 16,
    };
    if ((err = esp_lcd_new_panel_ili9341(io, &pc, &s_panel)) != ESP_OK) return err;
    esp_lcd_panel_reset(s_panel);
    esp_lcd_panel_init(s_panel);
    esp_lcd_panel_disp_on_off(s_panel, true);

    gpio_set_direction(PIN_LCD_BL, GPIO_MODE_OUTPUT);
    ledc_timer_config_t bt = { .speed_mode = LEDC_LOW_SPEED_MODE, .timer_num = LEDC_TIMER_1,
        .duty_resolution = LEDC_TIMER_8_BIT, .freq_hz = 5000, .clk_cfg = LEDC_AUTO_CLK };
    ledc_timer_config(&bt);
    ledc_channel_config_t bc = { .gpio_num = PIN_LCD_BL, .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_1, .timer_sel = LEDC_TIMER_1, .duty = 255 * BL_PCT / 100 };
    ledc_channel_config(&bc);

    return display_ili9341_fill(0x0000);
}

esp_err_t display_ili9341_fill(uint16_t c)
{
    if (!s_panel) return ESP_ERR_INVALID_STATE;
    static uint16_t line[LCD_WIDTH];
    uint16_t sw = (c >> 8) | (c << 8);               // SPI 바이트 순서
    for (int i = 0; i < LCD_WIDTH; i++) line[i] = sw;
    for (int y = 0; y < LCD_HEIGHT; y++)
        esp_lcd_panel_draw_bitmap(s_panel, 0, y, LCD_WIDTH, y + 1, line);
    return ESP_OK;
}
