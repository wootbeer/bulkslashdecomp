/* by itself: its declarations differ from the others' */
#include "stage.h"

extern Object objects[112];
extern s32 check_far();
extern s32 free_object_parts();
extern s32 get_angles_to_player();
extern s32 new_shot();
extern s32 put_on_ground();
extern s32 scatter_object();
extern void slGetTranslate();
extern void slLoadTranslate();
extern s32 slPopMatrix();
extern s32 slPushUnitMatrix();
extern s32 slRandom();
extern void slRotY();
extern void slRotZ();
extern s32 slTranslate();
extern s32 turn_angle();
extern s32 turn_angle_limited();

void obj_dome_turret(s8 a0)
{
    s8 v11;
    s16 v150;
    s16 local[2];
    u8 local4[12];

    v11 = objects[a0].after;
    if (objects[a0].flags > 0) {
        objects[a0].flags |= -0x7EA0;
        objects[a0].hit_by |= -32640;
        put_on_ground(a0);
        get_angles_to_player(&objects[a0].position, local);
        objects[a0].shape = 0;
        objects[a0].radius = 64;
        objects[a0].turn_order = 2;
        objects[a0].model = 48;
        objects[a0].points = 30;
        objects[a0].life = 128;
        objects[a0].position.y -= 0x190000;
        objects[a0].angle.y = local[0];
        objects[a0].work[0] = 8;
        objects[a0].work[1] = 0;
        objects[v11].flags |= 64;
        objects[v11].position.x = 0x1B0000;
        objects[v11].position.y = 0;
        objects[v11].position.z = 0;
        objects[a0].angle.z = local[1];
        objects[v11].turn_order = 3;
        objects[v11].model = 49;
    } else {
        if (check_far(&objects[a0].position) < 0)
            free_object_parts(a0);
        if (!(objects[a0].age & 3)) {
            get_angles_to_player(&objects[a0].position, local);
            objects[a0].work[2] = local[0];
            objects[a0].work[3] = local[1];
        }
        objects[a0].angle.y = turn_angle(objects[a0].angle.y, objects[a0].work[2], 512);
        objects[v11].angle.z = turn_angle_limited(objects[v11].angle.z, objects[a0].work[3], 512, 0x2000);
        v150 = objects[a0].work[1];
        if (v150) {
            objects[v11].position.x = 0x1B0000 - v150 * 0x20000;
            objects[a0].work[1]--;
        }
        if (objects[a0].work[0]) {
            if (!--objects[a0].work[0] && slRandom() <= 0x7FFF)
                objects[a0].work[4] = 1;
        } else
            objects[a0].work[0] = (slRandom() & 15) + 16;
        if (objects[a0].work[4] && !(objects[a0].age & 3)) {
            if (!(objects[a0].hit & 256)) {
                slPushUnitMatrix();
                slLoadTranslate(objects[a0].position.x, objects[a0].position.y, objects[a0].position.z);
                slRotY((s16)-objects[a0].angle.y);
                slTranslate(0x1B0000, 0, 0);
                slRotZ((s16)-objects[v11].angle.z);
                slTranslate(0x260000, 0, 0);
                slGetTranslate(local4);
                slPopMatrix();
                new_shot(16, local4, 32, objects[a0].angle.y, objects[v11].angle.z);
                objects[a0].work[1] = 8;
            }
            objects[a0].work[4]--;
        }
        if (!objects[a0].life) {
            objects[a0].number = 0;
            objects[a0].argument = 0;
            objects[v11].argument = 0;
            scatter_object(a0);
        }
    }
}



