/* Stage objects */
#include "stage.h"

extern Object objects[112];
extern s32 check_off_map_or_solid(), check_far(), free_object_parts(), put_on_ground(), scatter_object(), slRandom();

s32 stop_at_walls(FIXED *position, FIXED *speed, FIXED radius, s32 bounce)
{
    s32 bit, hit, i;
    FIXED distance;

    bit = 1;
    hit = 0;
    for (i = 0; i < 3; i++) {
        if (speed[i]) {
            distance = radius;
            if (speed[i] < 0)
                distance = -radius;
            position[i] += distance;
            if (check_off_map_or_solid(position)) {
                if (bounce)
                    speed[i] = -speed[i];
                else
                    speed[i] = 0;
                hit |= bit;
            }
            position[i] -= distance;
        }
        bit <<= 1;
    }
    return hit;
}

void obj_barrel(u8 object)
{
    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x8000;
        objects[object].hit_by |= -0x8000;
        objects[object].shape = 0;
        objects[object].radius = 24;
        objects[object].life = 32;
        objects[object].model = 87;
        objects[object].turn_order = 2;
        objects[object].angle.y = slRandom();
        put_on_ground(object);
        objects[object].position.y -= 0xC0000;
    }
    if (check_far(&objects[object].position))
        free_object_parts(object);
    else if (!objects[object].life) {
        objects[object].number = 0;
        objects[object].turn_order = 9;
        scatter_object(object);
    }
}
