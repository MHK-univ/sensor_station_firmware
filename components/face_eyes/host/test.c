#include <stdio.h>
#include "../include/face_render.h"
static void dump(const char *fn, face_state_t s)
{
    FILE *f = fopen(fn, "wb"); uint16_t l[FACE_W];
    for (int y = 0; y < FACE_H; y++) { face_render_line(&s, y, l); fwrite(l, 2, FACE_W, f); }
    fclose(f);
}
int main(void)
{
    face_expr_t good = {36, 40, 170, 0, 0, 190, 255, 210};
    face_expr_t norm = {34, 38, 0, 25, 0, 255, 235, 150};
    face_expr_t bad  = {38, 26, 0, 30, 60, 255, 140, 120};
    dump("good.raw",  (face_state_t){good, 0, 0, 100, 0});
    dump("goodl.raw", (face_state_t){good, -18, 6, 100, 0});
    dump("goodb.raw", (face_state_t){good, 0, 0, 20, 0});
    dump("norm.raw",  (face_state_t){norm, 0, 0, 100, 0});
    dump("bad.raw",   (face_state_t){bad, 0, 0, 100, 100});
    dump("badm.raw",  (face_state_t){bad, 0, 0, 100, 50});
    return 0;
}
