/* Ship */
#include "stage.h"

typedef struct { s32 x[4]; } Block16;
extern Object objects[112];
extern s32 escort_objects[], ship_object;
extern u8 WORK_RAM_LOW[];
extern s32 new_object(), clear_gauge(), draw_gauge(), slDivFX(), rotate_matrix(), scatter_object(), slPopMatrix(), slPushUnitMatrix(), slSin();
extern s32 turn_angle(), free_object_parts(), slRandom(), check_far(), explode_object(), slMulFX();
extern void slGetTranslate(), slTranslate();

void new_ship_exhaust(s8 number)
{
    new_object(42, &objects[number].position, number, 1);
}

void draw_ship_shield(s8 number, s32 value)
{
    struct 
{ s16 f0; s16 f2; s16 f4; u8 pad0[2]; s16 f8; u8 pad1[2]; s32 f12; } values;

    values.f0 = 10;
    values.f2 = 2;
    values.f4 = 19;
    values.f8 = 2;
    values.f12 = slDivFX(0x18000000, objects[number].life * 0x10000);
    if (!value)
        draw_gauge(*((Block16 *)(&values)));
    else
        clear_gauge(*((Block16 *)(&values)));
}

void obj_escort(s8 object2)
{
    s32 object;
    Vector place;

    if (objects[object2].flags > 0) {
        objects[object2].flags |= -0x8000;
        objects[object2].hit_by |= 0x4000;
        objects[object2].shape = 0;
        objects[object2].radius = 32;
        objects[object2].angle.y = -0x4000;
        objects[object2].turn_order = 7;
        objects[object2].model = 74;
        objects[object2].life = 256;
        escort_objects[objects[object2].argument] = object2;
        objects[object2].work[0] = 0;
    } else {
        object = ship_object;
        if (ship_object >= 0) {
            slPushUnitMatrix();
            slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
            rotate_matrix(objects[object].turn_order, &objects[object].angle);
            if (objects[object2].argument)
                slTranslate(0, 0, 0x800000);
            else
                slTranslate(0, 0, -0x800000);
            slGetTranslate(&place);
            slPopMatrix();
            objects[object2].speed.x = place.x - objects[object2].position.x >> 5;
            objects[object2].speed.y = place.y - objects[object2].position.y >> 5;
            objects[object2].speed.z = place.z - objects[object2].position.z >> 5;
            objects[object2].work[1] = slSin(objects[object2].work[0]) >> 4;
            if (objects[object2].argument)
                objects[object2].work[0] += 512;
            else
                objects[object2].work[0] -= 512;
            objects[object2].angle.y = turn_angle(objects[object2].angle.y, objects[object].angle.y + objects[object2].work[1], 512);
            objects[object2].angle.z = turn_angle(objects[object2].angle.z, objects[object].angle.z, 512);
        }
        objects[object2].position.x += objects[object2].speed.x;
        objects[object2].position.y += objects[object2].speed.y;
        objects[object2].position.z += objects[object2].speed.z;
        if (!objects[object2].life || ship_object < 0) {
            objects[object2].argument = 0;
            scatter_object(object2);
        }
    }
}

void obj_ship_exhaust(s8 object)
{
    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7FC0;
        objects[object].matrix_flags |= 1;
        objects[object].shape = 0;
        objects[object].radius = 512;
        objects[object].turn_order = 6;
        objects[object].model = 88;
        objects[object].parent = (s8)objects[object].argument;
        objects[object].scale.x = 0x40000;
        objects[object].position.x = -0xA00000;
        objects[object].position.y = WORK_RAM_LOW;
        objects[object].position.z = 0;
        objects[object].angle.x = slRandom();
        objects[object].work[0] = 4;
    } else {
        if (!(--objects[object].work[0]))
            free_object_parts(object);
        objects[object].scale.x -= 0x10000;
        objects[object].scale.y += 0x4000;
        objects[object].scale.z = objects[object].scale.y;
        objects[object].angle.x += 0x3000;
    }
}

void obj_crate(s8 object)
{
    s16 step2;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7FC0;
        objects[object].hit_by |= -0x8000;
        objects[object].shape = 0;
        objects[object].radius = 16;
        objects[object].turn_order = 7;
        objects[object].model = objects[object].argument + 85;
        objects[object].points = 0;
        objects[object].life = 32;
        if (!objects[object].argument)
            objects[object].position.y -= 0x80000;
        else
            objects[object].position.y -= 0xC0000;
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
