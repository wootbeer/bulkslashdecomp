/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Object objects[112];
extern Player player;
extern Shot shots[64];
extern s16 radar_dot_counts[];
extern u16 *radar_dots[];
extern s32 slCos(), slMulFX(), slSin();
#define ABS(x) ((x) >= 0 ? (x) : -(x))
void find_radar_dots(void)
{
    FIXED x, z, sine, cosine;
    s32 i, dx, dz, column;
    s32 far, side, sum;
    s32 kind, shown;

    x = player.position.x;
    z = player.position.z;
    sine = slSin((s16)-player.yaw);
    cosine = slCos((s16)-player.yaw);
    for (i = 0; i < 112; i++) {
        if ((objects[i].flags & 257) == 257) {
            shown = 0;
            if (objects[i].kind == 8)
                shown = 1;
            if (objects[i].hit_by & 0x8080)
                shown++;
            if (shown) {
                dx = objects[i].matrix.place.x - x;
                dz = z;
                dz -= objects[i].matrix.place.z;
                side = ABS(dz);
                far = ABS(dx);
                if (far < side)
                    far = side;
                if ((u32)far >> 16 < 1280) {
                    column = (s16)((slMulFX(dx, cosine) - slMulFX(dz, sine)) >> 16);
                    dz = (s16)((slMulFX(dx, sine) + slMulFX(dz, cosine)) >> 16);
                    side = ABS(dz);
                    kind = ABS(column);
                    if (kind < side)
                        kind = side;
                    kind = (u16)kind;
                    if ((u32)kind < 960) {
                        column = ((column + 992) & 2016) >> 5;
                        column |= ((dz + 992) & 2016) * 2;
                        if (objects[i].kind == 8)
                            kind = 4;
                        else
                            kind = (u16)((objects[i].flags & 1536) >> 9);
                        *radar_dots[kind]++ = column;
                        radar_dot_counts[kind]++;
                    }
                }
            }
        }
    }
    for (i = 0; i < 64; i++) {
        if (shots[i].flags < 0 && shots[i].damage) {
            dx = shots[i].position.x - x;
            dz = z;
            dz -= shots[i].position.z;
            side = ABS(dz);
            far = ABS(dx);
            if (far < side)
                far = side;
            if ((u32)far >> 16 < 1280) {
                column = (s16)((slMulFX(dx, cosine) - slMulFX(dz, sine)) >> 16);
                dz = (s16)((slMulFX(dx, sine) + slMulFX(dz, cosine)) >> 16);
                side = ABS(dz);
                kind = ABS(column);
                if (kind < side)
                    kind = side;
                kind = (u16)kind;
                if ((u32)kind < 960) {
                    column = ((column + 992) & 2016) >> 5;
                    dz = ((dz + 992) & 2016) * 2;
                        dz |= column;
                    do { *radar_dots[2]++ = dz; } while (0);
                    radar_dot_counts[2]++;
                }
            }
        }
    }
}



