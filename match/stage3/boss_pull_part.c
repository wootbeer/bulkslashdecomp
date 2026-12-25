/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void slRotY(), slRotZ(), slUnitMatrix();
extern s32 abs(), slCalcPoint(), slPopMatrix(), slPushUnitMatrix();
typedef struct { s16 flags, hit, matrix_flags, hit_by; u16 kind; s16 number; u8 damage_type, shape; u16 radius, height; s16 step; FIXED position[3], speed[3], offset[3], hit_from[3], scale[3]; s16 middle[3]; u16 turn_order; s16 angle[3]; u8 parts, root; s8 before, after; u8 index, parent; s16 hidden; u16 model, frame; s16 sprite_flags; u16 color; ANGLE sprite_angle; FIXED sprite_scale; s16 life; u16 points, age, unknown_7A; s16 argument; u16 damage; FIXED m[3][3], place[3]; s16 work[32]; } ObjectArrays;
extern ObjectArrays objects[];
void boss_pull_part(s32 object, s32 part, s16 yaw, s16 pitch)
{
    FIXED offset[3], most[3], speed[3];
    s32 i;

    most[0] = objects[part].work[24] << 16;
    most[1] = objects[part].work[25] << 16;
    most[2] = objects[part].work[26] << 16;
    speed[0] = objects[part].work[16] << 16;
    speed[1] = objects[part].work[17] << 16;
    speed[2] = objects[part].work[18] << 16;
    slPushUnitMatrix();
    slRotZ((s16)-pitch);
    slRotY((s16)-yaw);
    slCalcPoint((objects[part].work[19] << 16) - objects[object].position[0], (objects[part].work[20] << 16) - objects[object].position[1], (objects[part].work[21] << 16) - objects[object].position[2], offset);
    for (i = 0; i <= 2; i++) {
        if (abs(offset[i]) > most[i]) {
            if (offset[i] >= 0)
                speed[i] = abs(speed[i]);
            else
                speed[i] = -abs(speed[i]);
        }
        if (objects[part].speed[i] < speed[i]) {
            objects[part].speed[i] += 0x4000;
            if (objects[part].speed[i] > speed[i])
                objects[part].speed[i] = speed[i];
        } else {
            objects[part].speed[i] -= 0x4000;
            if (objects[part].speed[i] < speed[i])
                objects[part].speed[i] = speed[i];
        }
    }
    slUnitMatrix(0);
    slRotY(yaw);
    slRotZ(pitch);
    slCalcPoint(objects[part].speed[0], objects[part].speed[1], objects[part].speed[2], objects[object].speed);
    slPopMatrix();
    objects[part].work[16] = (u32)speed[0] >> 16;
    objects[part].work[17] = (u32)speed[1] >> 16;
    objects[part].work[18] = (u32)speed[2] >> 16;
}



