/* Boss */
#include "stage.h"

typedef struct { s32 x[4]; } Block16;
extern Object objects[112];
extern u8 data_06048A04[];
extern void boss1_detach_part(), memcpy();
extern s32 clear_gauge(), draw_gauge(), slDivFX(), explode_object(), new_object(), free_object_parts();

s32 boss1_break_part(s32 object)
{
    s16 values[7][4];
    s16 life2;
    s32 index;

    memcpy(values, data_06048A04, 56);
    if (object < 0)
        return -1;
    life2 = objects[object].life;
    if (!life2) {
        boss1_detach_part(object);
        index = objects[object].argument - 3;
        objects[object].kind = 65;
        objects[object].turn_order = values[index][0];
        objects[object].work[0] = values[index][1];
        objects[object].work[1] = values[index][2];
        objects[object].work[2] = values[index][3];
        objects[object].work[3] = 0x1000;
        objects[object].speed.z = life2;
        objects[object].speed.y = life2;
        objects[object].speed.x = life2;
        if (index <= 1)
            objects[object].speed.x = values[index][3] * 0x1000000;
        objects[object].argument = 1;
        if (index) {
            objects[object].argument = 1;
            objects[object].argument |= 128;
        }
        return -1;
    }
    return object;
}

void draw_boss1_gauge(s32 object, s32 value)
{
    struct 
{ s16 f0; s16 f2; s16 f4; u8 pad0[2]; s16 f8; u8 pad1[2]; s32 f12; } values;
    s16 life2;

    values.f0 = 10;
    values.f2 = 2;
    values.f4 = 19;
    if (value >= 0) {
        life2 = objects[object].life;
        if (life2 >= 0 && value >= life2) {
            values.f8 = 0;
            values.f12 = slDivFX(value * 0x10000, objects[object].life * 0x10000);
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

void shot_unused_17(u8 which)
{
    free_object_parts(which);
}
