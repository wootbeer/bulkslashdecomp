/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 turn_angle();
extern s32 sound_play_at_2();
extern s32 slSin();
extern s32 slRandom();
extern s32 slMulFX();
extern s32 new_shots_fan();
extern s32 get_angles_to_player();
extern s32 free_object_parts();
extern s32 explode_object();
extern s32 check_far();
extern s32 angles_to_vector();
extern Object objects[112];
extern u16 strength;
void obj_last_boss_mine(s8 object)
{
    ANGLE angles[2];
    Vector next;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7EC0;
        objects[object].hit_by |= -0x7780;
        objects[object].shape = 0;
        objects[object].radius = 16;
        objects[object].model = 126;
        objects[object].turn_order = 7;
        objects[object].damage = 64;
        objects[object].life = 1;
        objects[object].points = 10;
        objects[object].work[0] = 0;
        objects[object].work[1] = slRandom();
        objects[object].work[2] = objects[object].angle.y;
        objects[object].unknown_7A = 64;
        angles_to_vector(objects[object].work[2], 0, 0x40000, &objects[object].speed);
        sound_play_at_2(30, &objects[object].position);
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        switch (objects[object].step) {
        case 0:
            next.y = objects[object].position.y + objects[object].speed.y;
            if (next.y < -0x200000) {
                if (objects[object].speed.y < 0x100000)
                    objects[object].speed.y += 0x10000;
            } else {
                objects[object].position.y = -0x200000;
                objects[object].speed.y = 0;
                objects[object].step++;
                objects[object].work[4] = objects[object].position.y >> 16;
            }
            break;
        case 1:
            objects[object].position.y = objects[object].work[4] * 0x10000 + slMulFX(slSin(objects[object].work[0]), 0x80000);
            objects[object].work[0] += 2048;
            if (!(objects[object].age & 7)) {
                get_angles_to_player(&objects[object].position, angles);
                objects[object].work[3] = angles[0];
            }
            objects[object].work[2] = turn_angle(objects[object].work[2], objects[object].work[3] + (slMulFX(0x40000000, slSin((s16)(objects[object].work[1] * 512))) >> 16), 512);
            angles_to_vector(objects[object].work[2], 0, 0x40000, &objects[object].speed);
            objects[object].work[1] = objects[object].work[1] + 1 & 127;
            break;
        }
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        objects[object].angle.y += 512;
        objects[object].angle.z += 1024;
        if (!--objects[object].unknown_7A || !objects[object].life) {
            if (!objects[object].life) {
                objects[object].argument = 0x2000;
                explode_object(object);
            } else {
                free_object_parts(object);
                get_angles_to_player(&objects[object].position, angles);
                { u16 count = ((strength | 0x2000) & 0xE000) >> 13; new_shots_fan(0, &objects[object].position, 0x8018, angles[0], angles[1], count); }
            }
        }
    }
}


