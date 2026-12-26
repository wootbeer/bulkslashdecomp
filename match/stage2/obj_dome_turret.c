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

void obj_dome_turret(s8 object)
{
    s8 gun;
    s16 kick;
    ANGLE angles[2];
    Vector muzzle;

    gun = objects[object].after;
    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7EA0;
        objects[object].hit_by |= -32640;
        put_on_ground(object);
        get_angles_to_player(&objects[object].position, angles);
        objects[object].shape = 0;
        objects[object].radius = 64;
        objects[object].turn_order = 2;
        objects[object].model = 48;
        objects[object].points = 30;
        objects[object].life = 128;
        objects[object].position.y -= 0x190000;
        objects[object].angle.y = angles[0];
        objects[object].work[0] = 8;
        objects[object].work[1] = 0;
        objects[gun].flags |= 64;
        objects[gun].position.x = 0x1B0000;
        objects[gun].position.y = 0;
        objects[gun].position.z = 0;
        objects[object].angle.z = angles[1];
        objects[gun].turn_order = 3;
        objects[gun].model = 49;
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        if (!(objects[object].age & 3)) {
            get_angles_to_player(&objects[object].position, angles);
            objects[object].work[2] = angles[0];
            objects[object].work[3] = angles[1];
        }
        objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], 512);
        objects[gun].angle.z = turn_angle_limited(objects[gun].angle.z, objects[object].work[3], 512, 0x2000);
        kick = objects[object].work[1];
        if (kick) {
            objects[gun].position.x = 0x1B0000 - kick * 0x20000;
            objects[object].work[1]--;
        }
        if (objects[object].work[0]) {
            if (!--objects[object].work[0] && slRandom() <= 0x7FFF)
                objects[object].work[4] = 1;
        } else
            objects[object].work[0] = (slRandom() & 15) + 16;
        if (objects[object].work[4] && !(objects[object].age & 3)) {
            if (!(objects[object].hit & 256)) {
                slPushUnitMatrix();
                slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                slRotY((s16)-objects[object].angle.y);
                slTranslate(0x1B0000, 0, 0);
                slRotZ((s16)-objects[gun].angle.z);
                slTranslate(0x260000, 0, 0);
                slGetTranslate(&muzzle);
                slPopMatrix();
                new_shot(16, &muzzle, 32, objects[object].angle.y, objects[gun].angle.z);
                objects[object].work[1] = 8;
            }
            objects[object].work[4]--;
        }
        if (!objects[object].life) {
            objects[object].number = 0;
            objects[object].argument = 0;
            objects[gun].argument = 0;
            scatter_object(object);
        }
    }
}
