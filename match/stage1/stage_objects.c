/* Stage objects */
#include "stage.h"

extern Object objects[112];
extern u8 object_placed[];
extern s32 check_far(), explode_object(), free_object_parts(), new_object(), put_on_ground(), slMulFX(), slRandom(), slSin();

void forget_object_place(s8 number2)
{
    s16 object_placed2;

    object_placed2 = objects[number2].number;
    if (object_placed2)
        object_placed[object_placed2]--;
    objects[number2].number = 0;
}

void obj_rocket_tank(s8 object)
{
    s16 step2;
    s32 y2;
    Vector place;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7FC0;
        objects[object].hit_by |= -0x8000;
        put_on_ground(object);
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].turn_order = 2;
        objects[object].model = 78;
        objects[object].points = 5;
        objects[object].life = 64;
        objects[object].work[0] = 0;
        objects[object].position.y -= 0x180000;
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        step2 = objects[object].step;
        switch (step2) {
        case 0:
            if (!objects[object].life) {
                objects[object].number = 0;
                objects[object].step = 1;
                objects[object].age = 0xFFFF;
            }
            break;
        case 1:
            objects[object].position.y += objects[object].speed.y;
            objects[object].angle.y += objects[object].work[0];
            y2 = objects[object].speed.y;
            if (y2 > -0x100000)
                objects[object].speed.y = y2 - 0x2000;
            if (objects[object].work[0] <= 4095)
                objects[object].work[0] += 128;
            if (!(objects[object].age & 3)) {
                place.x = objects[object].position.x;
                place.y = objects[object].position.y + 0x180000;
                place.z = objects[object].position.z;
                new_object(15, &place, 0x3000, 1);
            }
            if (objects[object].position.y < -0x2580000) {
                objects[object].argument = 0;
                explode_object(object);
            }
            break;
        }
    }
}

void obj_car(s8 object)
{
    s16 step2;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7FC0;
        objects[object].hit_by |= -0x8000;
        objects[object].shape = 0;
        objects[object].radius = 16;
        objects[object].turn_order = 7;
        objects[object].model = objects[object].argument + 91;
        objects[object].points = 0;
        objects[object].life = 32;
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        step2 = objects[object].step;
        switch (step2) {
        case 0:
            if (!objects[object].life) {
                objects[object].number = 0;
                objects[object].hit_by &= 0x7F7F;
                objects[object].step = 1;
                objects[object].speed.y = -slMulFX(slRandom(), 0x80000) - 0x80000;
                objects[object].work[0] = slRandom() & 1;
                objects[object].work[1] = objects[object].position.y >> 16;
                new_object(15, &objects[object].position, 0, 1);
            }
            break;
        case 1:
            objects[object].position.y += objects[object].speed.y;
            objects[object].speed.y += 0x10000;
            if (objects[object].work[0] & 1)
                objects[object].angle.z += 512;
            else
                objects[object].angle.z -= 512;
            if (objects[object].speed.y > 0 && objects[object].position.y >= objects[object].work[1] * 0x10000) {
                objects[object].argument = 0x2000;
                explode_object(object);
            }
            break;
        }
    }
}

void obj_sailboat(s8 object)
{
    s16 step2;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7FC0;
        objects[object].hit_by |= -0x8000;
        objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = 0x18000));
        objects[object].shape = 0;
        objects[object].radius = 16;
        objects[object].turn_order = 6;
        objects[object].model = objects[object].argument + 88;
        objects[object].points = 0;
        objects[object].life = 16;
        objects[object].work[0] = slRandom();
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        step2 = objects[object].step;
        switch (step2) {
        case 0:
            objects[object].offset.y = slSin(objects[object].work[0]) * 2;
            objects[object].work[0] += 1024;
            break;
        case 1:
            if (objects[object].work[0])
                objects[object].angle.x += 2048;
            else
                objects[object].angle.x -= 2048;
            if (!(--objects[object].work[1])) {
                objects[object].argument = 0x4000;
                explode_object(object);
            }
            break;
        }
        if (!objects[object].life && !objects[object].step) {
            objects[object].number = 0;
            objects[object].hit_by &= 0x7F7F;
            objects[object].step = 1;
            objects[object].work[0] = slRandom() & 1;
            objects[object].work[1] = 8;
        }
    }
}
