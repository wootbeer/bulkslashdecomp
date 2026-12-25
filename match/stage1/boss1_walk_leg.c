/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Object objects[112];
extern void boss1_bend_leg();
extern s32 slMulFX();
extern u32 slSquart();
void boss1_walk_leg(s32 a0, s32 a1, s32 a2, s32 a3)
{
    s32 n, x, y, z, unset, sum;
    Vector unused;

    n = a3 ? 16 : 32;
    a2++;
    a2 -= n;
    objects[a1].position.z += a0;
    if (a0 >= 0)
        objects[a1].position.y = objects[a1].speed.y;
    else
        {
        x = (a2 * a2 * 0x10000 >> 4) - (n << 16) * 2;
        objects[a1].position.y = x + objects[a1].speed.y;
    }
    x = objects[a1].position.x >> 2;
    if (x < 0)
        x = -x;
    x = slMulFX(x, x);
    y = objects[a1].position.y - objects[a1].work[0] * 0x10000 >> 2;
    if (y < 0)
        y = -y;
    y = slMulFX(y, y);
    z = objects[a1].position.z - objects[a1].work[1] * 0x10000 >> 2;
    if (z < 0)
        z = -z;
    z = slMulFX(z, z);
    x = slSquart(x + y + z >> 12) << 16;
    boss1_bend_leg(a1, (s16)(x / 1600), unset);
}



