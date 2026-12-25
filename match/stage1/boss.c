/* Boss */
#include "stage.h"

typedef struct { s32 x[4]; } Block16;
extern Object objects[112];
extern u8 data_06048A04[];
extern s8 object_destroyed[];
extern void boss1_detach_part(), memcpy(), slLoadMatrix(), slRotX();
extern s32 new_object(), new_shot(), slCalcPoint(), clear_gauge(), draw_gauge(), slDivFX(), explode_object(), free_object_parts();

s32 boss1_break_part(s32 number)
{
    s16 values[7][4];
    s16 life2;
    s32 index;

    memcpy(values, data_06048A04, 56);
    if (number < 0)
        return -1;
    life2 = objects[number].life;
    if (!life2) {
        boss1_detach_part(number);
        index = objects[number].argument - 3;
        objects[number].kind = 65;
        objects[number].turn_order = values[index][0];
        objects[number].work[0] = values[index][1];
        objects[number].work[1] = values[index][2];
        objects[number].work[2] = values[index][3];
        objects[number].work[3] = 0x1000;
        objects[number].speed.z = life2;
        objects[number].speed.y = life2;
        objects[number].speed.x = life2;
        if (index <= 1)
            objects[number].speed.x = values[index][3] * 0x1000000;
        objects[number].argument = 1;
        if (index) {
            objects[number].argument = 1;
            objects[number].argument |= 128;
        }
        return -1;
    }
    return number;
}

void boss1_launch_missile(s32 number, s32 index)
{
    s16 values[2];
    s16 value[6][3] = {16, -40, -40, -16, -40, -40, 16, 0, -40, -16, 0, -40, 16, 40, -40, -16, 40, -40};

    if (!object_destroyed[0] && !object_destroyed[4]) {
        values[0] = objects[objects[number].root].angle.y;
        values[1] = -0x1000;
        slLoadMatrix(&objects[number].matrix);
        slRotX(values[1]);
        slCalcPoint(value[index][0] * 0x10000, value[index][1] * 0x10000, value[index][2] * 0x10000, &objects[number].speed);
        if (new_shot(1, &objects[number].speed, 0x2010 - index * 512, values[0] - 0x4000, -values[1]) >= 0)
            new_object(15, &objects[number].speed, 0x3000, 0);
    }
}

void draw_boss1_gauge(s32 part, s32 value)
{
    struct 
{ s16 f0; s16 f2; s16 f4; u8 pad0[2]; s16 f8; u8 pad1[2]; s32 f12; } values;
    s16 life2;

    values.f0 = 10;
    values.f2 = 2;
    values.f4 = 19;
    if (value >= 0) {
        life2 = objects[part].life;
        if (life2 >= 0 && value >= life2) {
            values.f8 = 0;
            values.f12 = slDivFX(value * 0x10000, objects[part].life * 0x10000);
            draw_gauge(*((Block16 *)(&values)));
        } else
            clear_gauge(*((Block16 *)(&values)));
    } else
        clear_gauge(*((Block16 *)(&values)));
}

void obj_boss1_broken_part(u8 object)
{
    if (objects[object].flags > 0) {
        objects[object].flags |= -0x8000;
        objects[object].age = 0;
    } else if (objects[object].work[4] > 0)
        objects[object].work[4]--;
    else if (objects[object].age > 128 || objects[object].position.y >= 0) {
        objects[object].argument = 0;
        explode_object(object);
    } else {
        if (objects[object].argument && !(objects[object].age & 3))
            new_object(15, &objects[object].position, 0x3100, 0);
        objects[object].angle.x += objects[object].work[0];
        objects[object].angle.y += objects[object].work[1];
        objects[object].angle.z += objects[object].work[2];
        objects[object].speed.y += objects[object].work[3] * 4;
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
    }
}

void shot_unused_17(u8 shot)
{
    free_object_parts(shot);
}
