/* Stage objects */
#include "stage.h"

extern Object objects[112];
extern u8 object_placed[], data_06046FE4[];
extern s16 message_wanted, targets_left;
extern s8 object_destroyed[];
extern s32 check_far(), explode_object(), free_later_parts(), free_object_parts(), music_fade_to(), new_object(), put_on_ground(), say_line();
extern s32 slMulFX(), slRandom(), slSin(), slLocate();
extern void slPrint();

void forget_object_place(s8 number2)
{
    s16 object_placed2;

    object_placed2 = objects[number2].number;
    if (object_placed2)
        object_placed[object_placed2]--;
    objects[number2].number = 0;
}

void obj_target(s8 object3)
{
    s8 object, object2;
    s16 step2;

    object = objects[object3].after;
    if (objects[object3].flags > 0)
        if (object_destroyed[objects[object3].argument & 255])
            free_object_parts(object3);
        else {
            objects[object3].flags |= -0x7FC0;
            put_on_ground(object3);
            objects[object3].shape = 0;
            objects[object3].radius = 32;
            objects[object3].turn_order = 0;
            objects[object3].model = 81;
            objects[object3].points = 100;
            objects[object3].life = 512;
            objects[object3].position.y -= 0x210000;
            objects[object].flags |= 128;
            objects[object].model = 656;
            objects[object].color = 14720;
            objects[object].position.x = 0;
            objects[object].position.y = -0x460000;
            objects[object].position.z = 0;
            objects[object].sprite_scale = 0x18000;
            if (objects[object3].argument < 0 && targets_left != 1) {
                objects[object3].step = 2;
                objects[object3].hidden = -1;
                objects[object].hidden = -1;
            } else {
                objects[object3].flags |= 256;
                objects[object3].hit_by |= -0x8000;
            }
        }
    else {
        if (check_far(&objects[object3].position) < 0)
            free_object_parts(object3);
        step2 = objects[object3].step;
        switch (step2) {
        case 0:
            objects[object].position.y = slMulFX(slSin(objects[object3].work[2]), 0x40000) - 0x460000;
            objects[object3].work[2] += 2048;
            if (!objects[object3].life) {
                objects[object3].step = -1;
                objects[object3].work[0] = 16;
            }
            break;
        case 2:
            if (targets_left == 1) {
                objects[object3].step = 0;
                objects[object3].hidden = 0;
                objects[object].hidden = 0;
                objects[object3].flags |= 256;
                objects[object3].hit_by |= -0x8000;
            }
            break;
        default:
            if (!(objects[object3].age & 1)) {
                object2 = new_object(15, &objects[object3].position, 3, 1);
                if (object2 >= 0) {
                    objects[object2].work[0] = slRandom();
                    objects[object2].work[1] = 0x3800;
                    objects[object2].work[2] = 24;
                    objects[object2].work[3] = 32;
                    objects[object2].work[4] = 64;
                    objects[object2].work[5] = 32;
                }
            }
            if (!(--objects[object3].work[0])) {
                new_object(24, &objects[object3].position, 3, 0);
                if (objects[object3].argument < 0)
                    new_object(13, &objects[object3].position, 0, 0);
                object_destroyed[objects[object3].argument & 255] = 1;
                objects[object3].argument = 0;
                free_later_parts(object3, 1);
                explode_object(object3);
                targets_left--;
                message_wanted = 1;
                if (targets_left == 1)
                    music_fade_to(2, 32);
                say_line(2, 0);
            }
            break;
        }
    }
}

void obj_signboard(s8 object)
{
    s16 value[4][4] = {{12, 71, 16, -2}, {12, 73, 16, -2}, {12, 75, 16, -2}, {12, 76, 16, -2}};

    if ((objects[object].argument & 15) > 5)
        slPrint(data_06046FE4, slLocate(10, 10));
    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7FC0;
        objects[object].hit_by |= -0x8000;
        put_on_ground(object);
        objects[object].position.y -= value[objects[object].argument & 15][0] * 0x10000;
        objects[object].shape = 0;
        objects[object].radius = value[objects[object].argument & 15][2];
        objects[object].turn_order = 7;
        objects[object].model = value[objects[object].argument & 15][1];
        objects[object].points = 0;
        objects[object].life = 16;
        objects[object].work[1] = value[objects[object].argument & 15][3];
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        switch (objects[object].step) {
        case 1:
            objects[object].position.x += objects[object].speed.x;
            objects[object].position.y += objects[object].speed.y;
            objects[object].position.z += objects[object].speed.z;
            objects[object].speed.y += 0x10000;
            if (!(objects[object].work[0] & 1))
                objects[object].angle.y += 0x2000;
            else
                objects[object].angle.y -= 0x2000;
            if (!(objects[object].work[0] & 2))
                objects[object].angle.z += 0x2000;
            else
                objects[object].angle.z -= 0x2000;
            if (objects[object].speed.y > 0 && objects[object].position.y >= objects[object].work[1] * 0x10000) {
                objects[object].step++;
                objects[object].position.y = objects[object].work[1] * 0x10000;
            }
            break;
        case 2:
            if (objects[object].angle.z != 0x4000)
                if (!(objects[object].work[0] & 2))
                    objects[object].angle.z += 0x2000;
                else
                    objects[object].angle.z -= 0x2000;
            else {
                objects[object].argument = 0x2000;
                explode_object(object);
            }
            break;
        }
        if (!objects[object].life && !objects[object].step) {
            objects[object].number = 0;
            objects[object].hit_by &= 0x7F7F;
            objects[object].step = 1;
            objects[object].speed.x = slMulFX(slRandom(), 0x80000) - 0x40000;
            objects[object].speed.y = -slMulFX(slRandom(), 0x80000) - 0x80000;
            objects[object].speed.z = slMulFX(slRandom(), 0x80000) - 0x40000;
            objects[object].work[0] = slRandom() & 3;
        }
    }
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
