/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void slRotY(), slRotZ();
extern s32 abs(), check_far(), free_object_parts(), get_angles_to_player(), new_shot(), put_on_ground(), scatter_object(), slGetTranslate(), slPopMatrix(), slPushMatrix(), slPushUnitMatrix(), slTranslate();
extern Object objects[112];
extern Player player;
void obj_heavy_turret(s8 object)
{
    Vector place;
    s16 parts[5][5] = { { 0, -18, 0, 59, 0 }, { 0, -7, 18, 67, 1 }, { 0, -7, -18, 60, 1 }, { 31, 0, 0, 61, 2 }, { 31, 0, 0, 61, 3 } };
    s32 i;
    s8 part;
    s16 value;

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8160;
        objects[object].hit_by |= 0x8080;
        put_on_ground(object);
        objects[object].shape = 0;
        objects[object].radius = 48;
        objects[object].turn_order = 7;
        objects[object].model = 58;
        objects[object].points = 150;
        objects[object].life = 512;
        objects[object].work[0] = 0;
        objects[object].position.y -= 0x290000;
        i = 0;
        part = objects[object].after;
        objects[part].matrix_flags |= 128;
        while (part >= 0) {
            objects[part].flags |= 64;
            objects[part].position.x = parts[i][0] << 16;
            objects[part].position.y = parts[i][1] << 16;
            objects[part].position.z = parts[i][2] << 16;
            objects[part].model = parts[i][3];
            objects[part].turn_order = 13;
            objects[part].parent = parts[i][4];
            i++;
            part = objects[part].after;
        }
    }
    if (check_far(&objects[object].position) < 0)
        free_object_parts(object);
    part = objects[object].after;
    if (!(objects[object].age & 3))
        get_angles_to_player(&objects[object].position, &objects[object].work[2]);
    value = objects[part].angle.y;
    if (value != objects[object].work[2]) {
        if ((u16)(objects[part].angle.y - objects[object].work[2]) < 0x8000) {
            objects[part].angle.y -= 512;
            if ((u16)(objects[part].angle.y - objects[object].work[2]) > 0x8000)
                objects[part].angle.y = objects[object].work[2];
        } else {
            objects[part].angle.y += 512;
            if ((u16)(objects[part].angle.y - objects[object].work[2]) < 0x8000)
                objects[part].angle.y = objects[object].work[2];
        }
    }
    value = objects[part].angle.z;
    if (value != objects[object].work[3]) {
        if (objects[part].angle.z > objects[object].work[3]) {
            if (objects[part].angle.z > -0x2000) {
                objects[part].angle.z -= 512;
                if (objects[part].angle.z < objects[object].work[3])
                    objects[part].angle.z = objects[object].work[3];
            }
        } else if (objects[part].angle.z < 0x2000) {
            objects[part].angle.z += 512;
            if (objects[part].angle.z > objects[object].work[3])
                objects[part].angle.z = objects[object].work[3];
        }
    }
    switch (objects[object].step) {
    case 0:
        if (abs(objects[object].position.x - player.position.x) < 0x2000000 && abs(objects[object].position.z - player.position.z) < 0x2000000) {
            objects[object].step++;
            objects[object].work[8] = 0;
            objects[object].work[9] = 8;
            objects[object].work[15] = 0;
        }
        if (objects[object].work[12] > 0)
            objects[object].work[12]--;
        break;
    case 1:
        if (abs(objects[object].position.x - player.position.x) > 0x2000000 || abs(objects[object].position.z - player.position.z) > 0x2000000)
            objects[object].step = 0;
        if (!objects[object].work[8] && !objects[object].work[9]) {
            if (objects[object].work[15] <= 4095)
                objects[object].work[15] += 256;
            else
                objects[object].work[8] = 8;
        }
        if (objects[object].work[9]) {
            if (objects[object].work[9] <= 15 && objects[object].work[15] > 0)
                objects[object].work[15] -= 512;
            objects[object].work[9]--;
        }
        if (objects[object].work[8] && !(objects[object].age & 1)) {
            slPushUnitMatrix();
            slTranslate(objects[object].position.x, objects[object].position.y - 0x120000, objects[object].position.z);
            slRotY((s16)-objects[part].angle.y);
            slRotZ((s16)-objects[part].angle.z);
            slPushMatrix();
            slPushMatrix();
            slTranslate(0x400000, -0x80000, -((objects[object].work[8] & 1) * 12) - 28 << 16);
            slGetTranslate(&place);
            new_shot(0, &place, 0x8018, objects[part].angle.y, objects[part].angle.z);
            slPopMatrix();
            slTranslate(0x400000, -0x80000, (objects[object].work[8] & 1) * 12 + 28 << 16);
            slGetTranslate(&place);
            new_shot(0, &place, 0x8018, objects[part].angle.y, objects[part].angle.z);
            slPopMatrix();
            if (!(objects[object].work[8] & 3)) {
                if (!(objects[object].work[8] & 4)) {
                    slTranslate(-0x200000, -0x80000, -0x1C0000);
                    slGetTranslate(&place);
                    new_shot(1, &place, 0x810, 0xA000 + objects[part].angle.y, 0x2000);
                } else {
                    extern void slTranslate(), slGetTranslate();

                    slTranslate(-0x200000, -0x80000, 0x1C0000);
                    slGetTranslate(&place);
                    new_shot(1, &place, 0x810, 0x6000 + objects[part].angle.y, 0x2000);
                }
            }
            slPopMatrix();
            if (!--objects[object].work[8])
                objects[object].work[9] = 32;
        }
        if (objects[object].work[12] <= 15)
            objects[object].work[12] += 4;
        objects[object].work[14] += objects[object].work[15];
        break;
    }
    if (!objects[object].life) {
        objects[object].number = 0;
        objects[object].work[14] = 2;
        if (objects[object].hit < 0)
            objects[object].argument = 128;
        else
            objects[object].argument = 0;
        part = objects[object].after;
        while (part >= 0) {
            objects[part].argument = 0;
            part = objects[part].after;
        }
        scatter_object(object);
    } else {
        part = object;
        object = objects[object].after;
        objects[object].position.y = -(objects[part].work[12] * 26 / 16 - 8 << 16);
        object = objects[object].after;
        objects[object].position.x = -((objects[part].work[8] & 1) << 19);
        objects[object].position.z = objects[part].work[12] + 18 << 16;
        object = objects[object].after;
        objects[object].position.x = -((objects[part].work[8] & 1) << 19);
        objects[object].position.z = -objects[part].work[12] - 18 << 16;
        object = objects[object].after;
        objects[object].position.x = objects[part].work[12] * 43 / 16 - 12 << 16;
        objects[object].angle.x = objects[part].work[14];
        object = objects[object].after;
        objects[object].position.x = objects[part].work[12] * 43 / 16 - 12 << 16;
        objects[object].angle.x = -objects[part].work[14];
        object = objects[object].after;
    }
}



