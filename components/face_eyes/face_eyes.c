#include "face_eyes.h"
#include <stdlib.h>
#include "face_render.h"
#include "display_ili9341.h"
#include "esp_heap_caps.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define FRAME_MS   40
#define BAND       DISPLAY_MAX_ROWS

//                            a   b  smile cover slant   R    G    B
static const face_expr_t EXPR[3] = {
    { 36, 40, 170,  0,  0, 190, 255, 210 },   // 좋음: 웃는 눈 ^ ^
    { 34, 38,   0, 25,  0, 255, 235, 150 },   // 보통: 살짝 졸린 눈
    { 38, 26,   0, 30, 60, 255, 140, 120 },   // 나쁨: 찡그린 눈 + 마스크
};
static const int LOOK[][2] = { {0,0}, {-20,0}, {20,0}, {0,-10}, {-16,8}, {16,8}, {0,0} };

static volatile int s_level = 0;
static uint16_t *s_buf;

void face_eyes_set_level(int level) { s_level = level < 0 ? 0 : level > 2 ? 2 : level; }

static int step_to(int cur, int tgt, int sp)
{
    return cur < tgt ? (cur + sp > tgt ? tgt : cur + sp) : (cur - sp < tgt ? tgt : cur - sp);
}

static void face_task(void *arg)
{
    face_state_t s = { EXPR[0], 0, 0, 100, 0 };
    int lvl = -1, tx = 0, ty = 0;
    int blink_dir = 0;                                   // -1 감는 중, +1 뜨는 중
    int next_blink = 60 + esp_random() % 80;             // 프레임 단위
    int next_look  = 40 + esp_random() % 60;
    int prev_mask = 1;                                   // 첫 프레임은 전체 갱신
    int frame = 0;

    while (1) {
        int want = s_level;
        if (want != lvl) { lvl = want; s.e = EXPR[lvl]; blink_dir = -1; }   // 표정 바뀔 때 깜빡

        // 깜빡임
        if (blink_dir == 0 && ++frame >= next_blink) { blink_dir = -1; frame = 0; next_blink = 60 + esp_random() % 80; }
        if (blink_dir < 0) { s.blink -= 40; if (s.blink <= 0) { s.blink = 0; blink_dir = 1; } }
        else if (blink_dir > 0) { s.blink += 25; if (s.blink >= 100) { s.blink = 100; blink_dir = 0; } }

        // 두리번 (나쁨일 땐 정면 위주)
        if (--next_look <= 0) {
            int k = lvl == 2 ? 0 : esp_random() % (sizeof(LOOK) / sizeof(LOOK[0]));
            tx = LOOK[k][0]; ty = LOOK[k][1];
            next_look = 40 + esp_random() % 80;
        }
        s.ox = step_to(s.ox, tx, 4);
        s.oy = step_to(s.oy, ty, 3);

        // 마스크 착용/해제
        s.mask_t = step_to(s.mask_t, lvl == 2 ? 100 : 0, 10);

        // 변경된 세로 범위만 전송
        int y0 = face_dirty_top();
        int y1 = (s.mask_t > 0 || prev_mask > 0) ? FACE_H : face_dirty_bottom(&s);
        prev_mask = s.mask_t;
        for (int y = y0; y < y1; y += BAND) {
            int rows = y + BAND > y1 ? y1 - y : BAND;
            for (int r = 0; r < rows; r++) face_render_line(&s, y + r, s_buf + r * FACE_W);
            display_ili9341_draw_rows(y, rows, s_buf);
        }
        vTaskDelay(pdMS_TO_TICKS(FRAME_MS));
    }
}

esp_err_t face_eyes_start(void)
{
    s_buf = heap_caps_malloc(FACE_W * BAND * sizeof(uint16_t), MALLOC_CAP_DMA);
    if (!s_buf) return ESP_ERR_NO_MEM;
    return xTaskCreate(face_task, "face", 4096, NULL, 3, NULL) == pdPASS ? ESP_OK : ESP_FAIL;
}
