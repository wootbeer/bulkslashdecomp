/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void slTranslate();
extern s32 abs(), angles_between(), angles_to_vector(), check_far(), collide_with_map(), distance(), free_object_parts(), get_angles_to_player(), new_shot(), new_shots_fan(), rotate_matrix(), scatter_object(), slCalcPoint(), slCos(), slMulFX(), slPopMatrix(), slPushUnitMatrix(), slRandom(), slSin(), turn_angle();
extern Object objects[112];
extern Player player;
extern u16 strength;
extern u32 slSquart();
void obj_crab_walker(s8 object)
{
    s8 part, i;
    FIXED forward;
    s32 speed;
    s16 angles[2];
    Vector place;
    s16 legs[2][4] = { { -22, 0, -22, 51 }, { -22, 0, 22, 52 } };

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8160;
        objects[object].hit_by |= 0x8080;
        objects[object].position.y -= 0x190000;
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].turn_order = 7;
        objects[object].model = 50;
        objects[object].points = 100;
        objects[object].life = 512;
        objects[object].work[1] = 0;
        objects[object].work[3] = objects[object].angle.y;
        objects[object].work[8] = 0;
        objects[object].work[9] = 0;
        objects[object].work[16] = 0;
        objects[object].work[28] = 0;
        objects[object].work[29] = objects[object].position.x >> 16;
        objects[object].work[30] = objects[object].position.y >> 16;
        objects[object].work[31] = objects[object].position.z >> 16;
        part = objects[object].after;
        i = 0;
        while (part >= 0) {
            objects[part].flags |= 64;
            objects[part].position.x = legs[i][0] << 16;
            objects[part].position.y = legs[i][1] << 16;
            objects[part].position.z = legs[i][2] << 16;
            objects[part].model = legs[i][3];
            objects[part].turn_order = 7;
            objects[part].work[0] = legs[i][0];
            i++;
            part = objects[part].after;
        }
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        forward = slMulFX(0x40000, slSin((s16)(objects[object].work[16] + 0x4000) & 0x7FFF));
        angles_to_vector(objects[object].angle.y, 0, forward, &objects[object].speed);
        collide_with_map(&objects[object].position, &objects[object].speed, 64, 24);
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        speed = slSquart((objects[object].speed.x >> 16) * (objects[object].speed.x >> 16) + (objects[object].speed.z >> 16) * (objects[object].speed.z >> 16));
        if (forward && (u32)speed < forward >> 1 >> 16 && objects[object].angle.y == objects[object].work[3])
            objects[object].work[3] = slRandom();
        if (!objects[object].work[8]) {
            if (!objects[object].work[9]) {
                if (abs(objects[object].position.x - player.position.x) < 0x2000000 && abs(objects[object].position.z - player.position.z) < 0x2000000)
                    objects[object].work[8] = 3;
            } else {
                objects[object].work[9]--;
            }
        }
        place.x = objects[object].work[29] << 16;
        place.y = objects[object].position.y;
        place.z = objects[object].work[31] << 16;
        if (objects[object].work[1]) {
            if (!--objects[object].work[1]) {
                if (!objects[object].work[28])
                    get_angles_to_player(&objects[object].position, angles);
                else
                    angles_between(&objects[object].position, &place, angles);
                objects[object].work[3] = angles[0];
            }
        } else
            objects[object].work[1] = (slRandom() & 31) + 32;
        objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[3], 512);
        if (!objects[object].work[28]) {
            if (distance(&objects[object].position, &place) > 0x3000000) {
                objects[object].work[28] = 1;
            }
        } else if (distance(&objects[object].position, &place) <= 0x3FFFFF) {
            objects[object].work[28] = 0;
        }
        if (objects[object].work[8]) {
            if (!(objects[object].age & 3)) {
                slPushUnitMatrix();
                slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                rotate_matrix(objects[object].turn_order, &objects[object].angle);
                slCalcPoint(0x500000, -0x70000, 0, &place);
                slPopMatrix();
                if (strength <= 0x7FFF)
                    new_shot(5, &place, 0x8018, objects[object].angle.y, 0);
                else
                    new_shots_fan(5, &place, 0x8018, objects[object].angle.y, 0, 3);
                if (!--objects[object].work[8])
                    objects[object].work[9] = 64;
            }
        }
        if (!objects[object].life) {
            objects[object].number = 0;
            objects[object].work[14] = 2;
            if (objects[object].hit < 0)
                objects[object].argument = 128;
            else
                objects[object].argument = 0;
            part = objects[object].after;
            do {
                objects[part].argument = 0x2000;
                part = objects[part].after;
            } while (part >= 0);
            scatter_object(object);
        } else {
            objects[object].offset.y = slSin((s16)(objects[object].work[16] + 0x4000) & 0x7FFF) * 4;
            objects[object].work[16] += 1024;
            part = object;
            object = objects[object].after;
            objects[object].position.x = (objects[object].work[0] << 16) + slMulFX(slSin(objects[part].work[16]), 0x100000);
            if (objects[part].work[16] > -0x4000 && objects[part].work[16] < 0x4000)
                objects[object].position.y = slMulFX(slCos(objects[part].work[16]), -0x80000);
            else
                objects[object].position.y = 0;
            object = objects[object].after;
            objects[object].position.x = (objects[object].work[0] << 16) + slMulFX(slSin((s16)-objects[part].work[16]), 0x100000);
            if ((u16)objects[part].work[16] > 0x4000 && (u16)objects[part].work[16] < 0xC000)
                objects[object].position.y = slMulFX(slCos((s16)-objects[part].work[16]), 0x80000);
            else
                objects[object].position.y = 0;
        }
    }
}



