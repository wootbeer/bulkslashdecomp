/* Common objects */
#include "stage.h"

extern Object objects[112];
extern s32 check_map(), explode_object(), free_object();

void obj_falling(u8 object)
{
    objects[object].position.x += objects[object].speed.x;
    objects[object].position.y += objects[object].speed.y;
    objects[object].position.z += objects[object].speed.z;
    objects[object].speed.y += 0x10000;
    if ((objects[object].speed.y > 0 && objects[object].position.y >= 0) || check_map(&objects[object].position))
        explode_object(object);
}

void obj_item_taken(u8 object)
{
    s16 values[8][2];
    s16 number2;

    values[0][0] = 579;
    values[0][1] = 288;
    values[1][0] = 579;
    values[1][1] = 288;
    values[2][0] = 580;
    values[2][1] = 288;
    values[3][0] = 581;
    values[3][1] = 288;
    values[4][0] = 582;
    values[4][1] = 288;
    values[5][0] = 583;
    values[5][1] = 336;
    values[6][0] = 584;
    values[6][1] = 336;
    values[7][0] = 699;
    values[7][1] = 336;
    if (objects[object].flags > 0) {
        objects[object].flags |= -32640;
        objects[object].shape = 0;
        objects[object].radius = 64;
        objects[object].sprite_flags = 0;
        objects[object].hidden = 0;
        objects[object].model = values[objects[object].argument][0];
        objects[object].frame = 0;
        objects[object].color = values[objects[object].argument][1] | 0x3800;
        objects[object].sprite_scale = 0x10000;
        objects[object].work[0] = 16;
    } else {
        objects[object].position.y -= 0x20000;
        if (!(--objects[object].work[0])) {
            number2 = objects[object].number;
            if (number2)
                if (number2 < 0)
                    objects[object].number &= 0x7FFF;
                else
                    objects[object].number = 0;
            free_object(object);
        }
    }
}
