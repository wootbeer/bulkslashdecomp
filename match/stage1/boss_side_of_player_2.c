/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Player player;
extern s16 slAtan();
extern u32 slSquart();
s32 boss_side_of_player_2(Vector *a0, s16 a1, s32 *a2)
{
    s32 dx, dz, x, z;

    dx = player.position.x - a0->x;
    x = (dx >= 0 ? dx : -dx) >> 16;
    dz = player.position.z - a0->z;
    z = (dz >= 0 ? dz : -dz) >> 16;
    *a2 = slSquart(x * x + z * z);
    a1 = 0x4000 - a1;
    a1 += slAtan(dx, dz);
    if (!(a1 + 0x2000 & 0xC000))
        a1 = 3;
    else if (a1 > 0)
        a1 = 1;
    else
        a1 = 2;
    return a1;
}




