#pragma once
#include <stdint.h>

#define FACE_W 240
#define FACE_H 320

typedef struct {
    int a, b;          // 눈 반폭/반높이(px)
    int smile;         // 아래쪽 깎기(%) — 웃는 눈 ^ ^
    int cover;         // 윗눈꺼풀 가림(%)
    int slant;         // 눈꼬리 기울기(%) — +면 찡그림
    uint8_t r, g, bl;  // 눈 색
} face_expr_t;

typedef struct {
    face_expr_t e;
    int ox, oy;        // 시선 이동(px)
    int blink;         // 100=뜸 … 0=감음
    int mask_t;        // 0~100 마스크 착용 진행도
} face_state_t;

/** RGB565(SPI 바이트 스왑 완료) 한 줄(240px) 렌더링 */
void face_render_line(const face_state_t *s, int y, uint16_t *line);
/** 눈/마스크가 닿는 세로 범위 */
int face_dirty_top(void);
int face_dirty_bottom(const face_state_t *s);
