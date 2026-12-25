/* Boss 3 */
#include "stage.h"

typedef struct { s16 f0; } Of_strength;
extern Object objects[112];
extern u8 WORK_RAM_LOW[];
extern u16 strength;
extern s32 slSin(), slMulFX(), free_object_parts(), sound_play_at_2(), angles_to_vector(), slPushUnitMatrix(), slPopMatrix(), slCalcPoint();
extern s32 new_shots_fan(), new_shot(), get_angles_to_player();
extern void slLoadMatrix();

void boss_7_3_fold(s8 object, s16 angle, s16 lag)
{
    s16 i;

    i = 0;
    while (object >= 0) {
        objects[object].scale.x = (objects[object].scale.z = slSin((s16)((angle + 0x4000) & 0x7FFF)));
        objects[object].scale.y = slSin((s16)((angle + (ANGLE)(lag + 0x4000)) & 0x7FFF));
        if (i) {
            objects[object].position.x = slMulFX(objects[object].scale.x, objects[object].speed.x);
            objects[object].position.y = slMulFX(objects[object].scale.y, objects[object].speed.y);
            objects[object].position.z = slMulFX(objects[object].scale.z, objects[object].speed.z);
        }
        i++;
        object = objects[object].after;
    }
}

s32 check_off_boss_room(position)
    Vector *position;
{
    s32 result;

    if ((u32)(position->x - 0x1A000000) <= 0x3C00000)
        if ((u32)(position->z - 0x1A000000) <= 0x3C00000)
            if ((u32)(position->y + 0x2000000) > 0x2000000)
                result = -1;
            else
                result = 0;
        else
            result = -1;
    else
        result = -1;
    return result;
}

void obj_boss_7_3_shock_ring(s8 object)
{
    u8 values[12];

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x8000;
        objects[object].hit_by |= -32640;
        objects[object].shape = 0;
        objects[object].radius = 160;
        objects[object].model = 106;
        objects[object].turn_order = 2;
        objects[object].life = -1;
        objects[object].damage = 128;
        objects[object].damage_type = 4;
        objects[object].scale.x = (objects[object].scale.z = 0x40000);
        objects[object].speed.y = 0x20000;
        sound_play_at_2(17, &objects[object].position);
    } else {
        objects[object].scale.y += objects[object].speed.y;
        objects[object].speed.y -= 0x10000;
        if (objects[object].scale.y <= 0)
            free_object_parts(object);
        objects[object].angle.y += 3072;
    }
}

void obj_boss_7_3_pillar(s8 object)
{
    Vector unused;
    s16 pillar;
    s32 height;

    pillar = objects[object].after;
    if (objects[object].flags > 0) {
        objects[object].flags |= -0x8000;
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].model = 107;
        objects[object].scale.y = 0;
        objects[pillar].hit_by |= -0x7F80;
        objects[pillar].position.z = 0;
        objects[pillar].position.y = 0;
        objects[pillar].position.x = 0;
        objects[pillar].shape = 1;
        objects[pillar].radius = 32;
        objects[pillar].height = 32;
        objects[pillar].hidden = -1;
        objects[pillar].life = -1;
        objects[pillar].damage = 128;
        objects[pillar].damage_type = 4;
        angles_to_vector(objects[object].angle.y, objects[object].angle.z, 0x200000, &objects[object].speed);
        sound_play_at_2(29, &objects[object].position);
    } else {
        if (check_off_boss_room(&objects[object].position) < 0)
            free_object_parts(object);
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        objects[object].scale.y = slMulFX(0x40000, slSin(objects[object].work[0] & 0x7FFF));
        objects[object].work[0] += 2048;
        height = slMulFX(0x480000, objects[object].scale.y) >> 1;
        objects[pillar].position.y = -height;
        objects[pillar].height = height >> 16;
    }
}

void obj_boss_7_3_ball_trail(s8 object)
{
    Vector unused;
    ANGLE angles[2];

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x8000;
        objects[object].hit_by |= -0x7F80;
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].model = 105;
        objects[object].life = -1;
        objects[object].damage = 128;
        objects[object].damage_type = 0;
        slPushUnitMatrix();
        slLoadMatrix(&objects[objects[object].argument].matrix);
        slCalcPoint(0x1000000, 0x1000000, 0x100000, &objects[object].position);
        slPopMatrix();
        if (strength <= 0x7FFF)
            new_shot(3, &objects[object].position, 24, 0, 0);
        else {
            get_angles_to_player(&objects[object].position, angles);
            new_shots_fan(0, &objects[object].position, 0x8018, angles[0], angles[1], 3);
        }
    } else {
        objects[object].scale.x -= 0x4000;
        objects[object].scale.y = (objects[object].scale.z = objects[object].scale.x);
        if (objects[object].scale.y <= 0)
            free_object_parts(object);
    }
}
