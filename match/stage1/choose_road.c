/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Object objects[112];
extern Player player;
extern s32 check_road_ahead();
#define ABS(x) ((x) >= 0 ? (x) : -(x))
s32 choose_road(s8 number, s32 forward)
{
    s32 side;
    s16 x, z;
 s16 dx, dz;

    side = (u16)objects[number].angle.y >> 14;
    if (!objects[number].work[29]) {
        dx = player.position.x - objects[number].position.x >> 16;
        dz = player.position.z - objects[number].position.z >> 16;
    } else {
        dx = objects[number].work[30] - (objects[number].position.x >> 16);
        dz = objects[number].work[31] - (objects[number].position.z >> 16);
    }
    if (ABS(dx) > ABS(dz)) {
        if (dx > 0)
            x = 0;
        else
            x = 2;
        if (x != (side ^ 2) || forward < 0)
            if (check_road_ahead(&objects[number].position, x))
                return x;
        if (dz > 0)
            z = 1;
        else
            z = 3;
        if (z == (side ^ 2) && forward >= 0)
            return -1;
        if (check_road_ahead(&objects[number].position, z))
            return z;
    } else {
        if (dz > 0)
            z = 1;
        else
            z = 3;
        if (z != (side ^ 2) || forward < 0)
            if (check_road_ahead(&objects[number].position, z))
                return z;
        if (dx > 0)
            x = 0;
        else
            x = 2;
        if (x == (side ^ 2) && forward >= 0)
            return -1;
        if (check_road_ahead(&objects[number].position, x))
            return x;
    }
    if (forward >= 0)
        return -1;
    if (!objects[number].speed.x) {
        x ^= 2;
        if (check_road_ahead(&objects[number].position, x))
            return x;
        z ^= 2;
        return z;
    }
    if (check_road_ahead(&objects[number].position, z ^ 2))
 {
        z ^= 2;
        return z;
    }
    x ^= 2;
    return x;
}






