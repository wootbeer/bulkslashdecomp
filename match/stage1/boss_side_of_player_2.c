/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Player player;
extern s16 slAtan();
extern u32 slSquart();
s32 boss_side_of_player_2(Vector *place, s16 side, s32 *distance)
{
    s32 dx, dz, x, z;

    dx = player.position.x - place->x;
    x = (dx >= 0 ? dx : -dx) >> 16;
    dz = player.position.z - place->z;
    z = (dz >= 0 ? dz : -dz) >> 16;
    *distance = slSquart(x * x + z * z);
    side = 0x4000 - side;
    side += slAtan(dx, dz);
    if (!(side + 0x2000 & 0xC000))
        side = 3;
    else if (side > 0)
        side = 1;
    else
        side = 2;
    return side;
}
