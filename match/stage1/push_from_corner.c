/* by itself: its declarations differ from the others' */
#include "stage.h"

s32 push_from_corner(Vector *a0, Vector *a1, s16 *a2, Vector *a3){
    struct { s32 x, y; } d, e;
    s32 t, result;

    d.x = a2[0] * 0x10000 + a1->x - a0->x;
    d.y = a2[1] * 0x10000 + a1->y - a0->y;
    t = -(d.x * a2[2] + d.y * a2[3]) >> 1;
    e.x = t * a2[2] + d.x;
    e.y = t * a2[3] + d.y;
    if ((e.x < 0 ? -e.x : e.x) <= 0xB404F) {
        t = 0;
        if (a2[2] >= 0) {
            if (d.x > e.x)
                t = 1;
            if (a2[2] * 0x100000 + d.x < e.x)
                t = -1;
        } else {
            if (d.x < e.x)
                t = 1;
            if (a2[2] * 0x100000 + d.x > e.x)
                t = -1;
        }
        if (!t) {
            a0->x += a2[3] * 0xB404F + e.x;
            a0->y += e.y - a2[2] * 0xB404F;
        } else if (t > 0) {
            a3->x = d.x;
            a3->y = d.y;
        } else {
            a3->x = a2[2] * 0x100000 + d.x;
            a3->y = a2[3] * 0x100000 + d.y;
        }
        result = t ? -1 : 1;
    } else
        result = 0;
    return result;
}

