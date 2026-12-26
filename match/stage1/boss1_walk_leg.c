/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Object objects[112];
extern void boss1_bend_leg();
extern s32 slMulFX();
extern u32 slSquart();
void boss1_walk_leg(s32 step, s32 leg, s32 frame, s32 short_step)
{
    s32 half, x, y, z, unset, sum;
    Vector unused;

    half = short_step ? 16 : 32;
    frame++;
    frame -= half;
    objects[leg].position.z += step;
    if (step >= 0)
        objects[leg].position.y = objects[leg].speed.y;
    else
        {
        x = (frame * frame * 0x10000 >> 4) - (half << 16) * 2;
        objects[leg].position.y = x + objects[leg].speed.y;
    }
    x = objects[leg].position.x >> 2;
    if (x < 0)
        x = -x;
    x = slMulFX(x, x);
    y = objects[leg].position.y - objects[leg].work[0] * 0x10000 >> 2;
    if (y < 0)
        y = -y;
    y = slMulFX(y, y);
    z = objects[leg].position.z - objects[leg].work[1] * 0x10000 >> 2;
    if (z < 0)
        z = -z;
    z = slMulFX(z, z);
    x = slSquart(x + y + z >> 12) << 16;
    boss1_bend_leg(leg, (s16)(x / 1600), unset);
}
