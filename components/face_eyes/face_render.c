#include "face_render.h"
#include <stdlib.h>

#define EYE_CY    130
#define EYE_DX    52          // 화면 중앙에서 눈 중심까지
#define EYE_R     22          // 모서리 반경
#define MASK_TOP  205
#define MASK_H    100
#define MASK_X0   44
#define MASK_X1   196
#define MASK_R    18

#define RGB(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))
#define SW(c)        ((uint16_t)(((c) >> 8) | ((c) << 8)))

int face_dirty_top(void) { return 60; }
int face_dirty_bottom(const face_state_t *s) { return s->mask_t > 0 ? FACE_H : 205; }

static int in_round(int dx, int dy, int a, int b, int r)
{
    dx = abs(dx); dy = abs(dy);
    if (dx > a || dy > b) return 0;
    int ex = dx - (a - r), ey = dy - (b - r);
    if (ex > 0 && ey > 0 && ex * ex + ey * ey > r * r) return 0;
    return 1;
}

static void draw_eye(const face_state_t *s, int cx, int cy, int sgn, int y, uint16_t *line)
{
    int a = s->e.a;
    int b = s->e.b * s->blink / 100;
    if (b < 3) b = 3;
    int dy = y - cy;
    if (dy < -b || dy > b) return;
    int r = EYE_R < b ? EYE_R : b;
    uint16_t col = SW(RGB(s->e.r, s->e.g, s->e.bl));

    int cover = 2 * b * s->e.cover / 100;
    int slant = b * s->e.slant / 100;
    int cut = b * s->e.smile / 100;
    int R = a + 6, ccy = cy + b + R - cut;

    for (int x = cx - a; x <= cx + a; x++) {
        if (x < 0 || x >= FACE_W) continue;
        if (!in_round(x - cx, dy, a, b, r)) continue;
        // 윗눈꺼풀(안쪽이 더 내려옴)
        int ylid = cy - b + cover + slant * (sgn * (x - cx) + a) / (2 * a);
        if (y < ylid) continue;
        // 웃는 눈: 아래를 원으로 깎음
        if (cut > 0) {
            int ddx = x - cx, ddy = y - ccy;
            if (ddx * ddx + ddy * ddy < R * R) continue;
        }
        line[x] = col;
    }
}

static void draw_mask(const face_state_t *s, int y, uint16_t *line)
{
    int top = FACE_H - s->mask_t * (FACE_H - MASK_TOP) / 100;
    int dy = y - top;
    if (dy < 0 || dy >= MASK_H) return;
    uint16_t body = SW(RGB(150, 200, 235)), pleat = SW(RGB(105, 155, 205)), strap = SW(RGB(230, 230, 230));
    int cx = (MASK_X0 + MASK_X1) / 2, a = (MASK_X1 - MASK_X0) / 2;
    // 귀 끈
    if ((dy >= 28 && dy < 35) || (dy >= 62 && dy < 69))
        for (int x = 0; x < FACE_W; x++) if (x < MASK_X0 + 6 || x > MASK_X1 - 6) line[x] = strap;
    // 본체 + 주름
    int hy = MASK_H / 2;
    for (int x = MASK_X0; x <= MASK_X1; x++) {
        if (!in_round(x - cx, dy - hy, a, hy, MASK_R)) continue;
        line[x] = (dy % 20 < 3 && dy > 12 && dy < MASK_H - 12) ? pleat : body;
    }
}

void face_render_line(const face_state_t *s, int y, uint16_t *line)
{
    for (int x = 0; x < FACE_W; x++) line[x] = 0;
    int cy = EYE_CY + s->oy;
    draw_eye(s, FACE_W / 2 - EYE_DX + s->ox, cy, +1, y, line);   // 왼쪽 눈: 안쪽 = +x
    draw_eye(s, FACE_W / 2 + EYE_DX + s->ox, cy, -1, y, line);   // 오른쪽 눈: 안쪽 = -x
    if (s->mask_t > 0) draw_mask(s, y, line);
}
