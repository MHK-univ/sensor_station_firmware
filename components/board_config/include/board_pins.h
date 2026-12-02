#pragma once
/* 보드 핀/배선 정보는 전부 여기서만 수정 */

// I2C 공용 버스 (BME280 0x76, PM2009 0x28, CM1107 0x31)
#define PIN_I2C_SDA        9
#define PIN_I2C_SCL        10

// CB-HCHO (UART1)
#define HCHO_UART_PORT     1
#define PIN_HCHO_TX        43
#define PIN_HCHO_RX        44

// 서보(꽃) / RGB LED
#define PIN_SERVO          4
#define PIN_LED_R          5
#define PIN_LED_G          6
#define PIN_LED_B          7
#define LED_ACTIVE_LEVEL   1      // 공통 애노드면 0

// 배터리 전압 (GPIO3 = ADC1_CH2, 분압비 1/2)
#define BAT_ADC_CHANNEL    2

// ILI9341 (SPI)  ※ TODO: 실제 하네스 배선에 맞게 확인/수정
#define PIN_LCD_MOSI       11
#define PIN_LCD_SCLK       12
#define PIN_LCD_CS         48   
#define PIN_LCD_DC         47
#define PIN_LCD_RST        21
#define PIN_LCD_BL         14
#define LCD_WIDTH          240
#define LCD_HEIGHT         320
