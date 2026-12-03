#include "dev_console.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "servo_flower.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"
#if CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG
#include "driver/usb_serial_jtag.h"
#include "driver/usb_serial_jtag_vfs.h"
#endif

#define CMD_BUF_LEN 32

static bool s_dev;

static void help(void)
{
    printf("\n[DEV] 명령어\n"
           "  a <deg>     절대 각도 이동      +[n] / -[n]  현재에서 n도(기본1) 이동\n"
           "  setclose [deg]  닫힘 각도 지정(생략 시 현재 각도)\n"
           "  setopen  [deg]  열림 각도 지정(생략 시 현재 각도)\n"
           "  open / close    저장된 열림/닫힘 각도로 이동(테스트)\n"
           "  status          현재 설정 확인\n"
           "  save            NVS 저장(재부팅 후에도 유지)\n"
           "  reset           기본값 19/80 복원(save 전까지 임시)\n"
           "  exit            dev 종료 → 자동 제어 복귀\n\n");
}

static void status(void)
{
    int c, o;
    servo_flower_get_range(&c, &o);
    printf("[DEV] 현재=%d  닫힘=%d  열림=%d\n", servo_flower_get_angle(), c, o);
}

static void handle_dev(char *line)
{
    char *cmd = strtok(line, " ");
    char *arg = strtok(NULL, " ");
    if (!cmd) return;
    int cur = servo_flower_get_angle(), c, o;
    servo_flower_get_range(&c, &o);

    if (cmd[0] == '+' || cmd[0] == '-') {
        int n = cmd[1] ? atoi(cmd + 1) : 1;
        if (n == 0) n = 1;
        int t = cur + (cmd[0] == '+' ? n : -n);
        servo_flower_goto(t);
        printf("[DEV] → %d\n", t < 0 ? 0 : t > 180 ? 180 : t);
    } else if (!strcmp(cmd, "a") && arg) {
        servo_flower_goto(atoi(arg));
        printf("[DEV] → %d\n", atoi(arg));
    } else if (!strcmp(cmd, "setclose")) {
        servo_flower_set_range(arg ? atoi(arg) : cur, o); status();
    } else if (!strcmp(cmd, "setopen")) {
        servo_flower_set_range(c, arg ? atoi(arg) : cur); status();
    } else if (!strcmp(cmd, "open"))  { servo_flower_goto(o); }
    else if (!strcmp(cmd, "close"))   { servo_flower_goto(c); }
    else if (!strcmp(cmd, "status"))  { status(); }
    else if (!strcmp(cmd, "save"))    {
        printf("[DEV] 저장 %s\n", servo_flower_save_range() == ESP_OK ? "완료" : "실패");
    } else if (!strcmp(cmd, "reset")) { servo_flower_set_range(19, 80); status(); }
    else if (!strcmp(cmd, "exit"))    {
        s_dev = false; servo_flower_set_manual(false);
        printf("[DEV] 종료 (자동 제어 복귀)\n");
    } else help();
}

static void console_task(void *arg)
{
    char line[CMD_BUF_LEN];
    int n = 0;
    setvbuf(stdin, NULL, _IONBF, 0);
    while (1) {
        int ch = getchar();
        if (ch == EOF) { clearerr(stdin); vTaskDelay(pdMS_TO_TICKS(20)); continue; }
        if (ch == '\r' || ch == '\n') {
            if (n == 0) continue;
            line[n] = 0; n = 0;
            putchar('\n');
            if (!s_dev) {
                if (!strcmp(line, "dev")) {
                    s_dev = true; servo_flower_set_manual(true);
                    printf("[DEV] 진입 — 센서 로그/자동 제어 일시 중지\n");
                    help(); status();
                }
            } else handle_dev(line);
        } else if ((ch == 0x08 || ch == 0x7f) && n > 0) {
            n--; printf("\b \b");
        } else if (isprint(ch) && n < CMD_BUF_LEN - 1) {
            line[n++] = (char)ch; putchar(ch);
        }
    }
}

esp_err_t dev_console_start(void)
{
#if CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG
    usb_serial_jtag_driver_config_t cfg = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    usb_serial_jtag_driver_install(&cfg);
    usb_serial_jtag_vfs_use_driver();      // stdin/stdout을 드라이버 경유로 전환
#endif
    return xTaskCreate(console_task, "dev_console", 3072, NULL, 3, NULL) == pdPASS
           ? ESP_OK : ESP_FAIL;
}
