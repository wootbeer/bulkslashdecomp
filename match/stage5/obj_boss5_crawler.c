/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 turn_angle();
extern s32 slRandom();
extern s32 scatter_object();
extern s32 new_shots_fan();
extern s32 new_shot();
extern s32 get_angles_to_player();
extern s32 angles_to_vector();
extern Object objects[112];
extern u16 strength;
void obj_boss5_crawler(s8 object)
{
    Vector unused;
    Vector next;
    ANGLE angles[2];
    s32 turned;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7F00;
        objects[object].hit_by |= -0x7F80;
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].turn_order = 7;
        objects[object].model = 120;
        objects[object].angle.y = slRandom();
        objects[object].angle.z = objects[object].argument;
        objects[object].points = 10;
        objects[object].life = 16;
        objects[object].unknown_7A = 256;
        objects[object].work[4] = 64;
    } else {
        switch (objects[object].step) {
        case 0:
            if (objects[object].angle.z >= 0)
                objects[object].speed.y += 0x10000;
            else
                objects[object].speed.y -= 0x10000;
            next.y = objects[object].position.y + objects[object].speed.y;
            if (objects[object].position.y + objects[object].speed.y > 0) {
                objects[object].position.y = 0;
                objects[object].speed.y = 0;
                objects[object].step = 1;
            }
            if (objects[object].position.y + objects[object].speed.y < -0x2000000) {
                objects[object].position.y = -0x2000000;
                objects[object].speed.y = 0;
                objects[object].step = 1;
            }
            break;
        case 1:
            angles_to_vector(objects[object].angle.y, objects[object].angle.z, 0x80000, &objects[object].speed);
            next.x = objects[object].position.x + objects[object].speed.x;
            next.y = objects[object].position.y + objects[object].speed.y;
            next.z = objects[object].position.z + objects[object].speed.z;
            turned = 0;
            switch (objects[object].work[0]) {
            case 0:
                if (next.x < 0x28600000 || next.x > 0x2BA00000) {
                    if ((u16)(objects[object].angle.y - 0x4000) > 0x7FFF)
                        objects[object].work[2] = 0;
                    else
                        objects[object].work[2] = -0x8000;
                    turned = 1;
                    turned = 1;
                }
                if (next.z < 0x12600000 || next.z > 0x15A00000) {
                    if (objects[object].angle.y >= 0)
                        objects[object].work[2] = 0x4000;
                    else
                        objects[object].work[2] = -0x4000;
                    turned = 1;
                }
                break;
            case 1:
                if (objects[object].angle.z >= 0) {
                    if (next.y < -0x1C00000)
                        turned = 1;
                } else if (next.y > -0x400000)
                    turned = 1;
                break;
            }
            if (turned) {
                objects[object].step++;
                objects[object].work[0] ^= 1;
                objects[object].work[1] = 32;
            }
            break;
        case 2:
            objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], 1024);
            objects[object].angle.z += 512;
            if (!--objects[object].work[1]) {
                objects[object].step = 1;
                objects[object].angle.y = objects[object].work[2];
            }
            angles_to_vector(objects[object].angle.y, objects[object].angle.z, 0x20000, &objects[object].speed);
            break;
        }
        if (objects[object].work[4]) {
            if (!--objects[object].work[4] && strength > 0x3FFF && slRandom() < 0x2000) {
                if (strength < 0x8000)
                    new_shot(0, &objects[object].position, 24, 0, 0);
                else {
                    get_angles_to_player(&objects[object].position, angles);
                    new_shots_fan(0, &objects[object].position, 0x8018, angles[0], angles[1], 3);
                }
            }
        } else
            objects[object].work[4] = turned = (slRandom() & 3) + 4;
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        if (objects[object].unknown_7A && !--objects[object].unknown_7A)
            objects[object].life = 0;
        objects[object].frame = (objects[object].frame + 1) & 7;
        if (!objects[object].life) {
            objects[object].argument = 0x2000;
            scatter_object(object);
        }
    }
}


