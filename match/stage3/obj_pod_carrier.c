/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void slGetTranslate();
extern s32 abs(), angles_to_vector(), check_far(), explode_object(), free_object_parts(), get_angles_to_player(), new_shot(), remove_object_part(), rotate_matrix(), scatter_object(), slCos(), slMulFX(), slPopMatrix(), slPushUnitMatrix(), slRandom(), slSin(), slTranslate(), turn_angle();
extern Object objects[112];
extern Player player;
void obj_pod_carrier(s8 object)
{
    s16 parts[3][9] = {
        { 0, 72, 0, 0, 0, 2, 32, 256, 100 },
        { 0, 73, 53, 9, -23, 13, 24, 64, 50 },
        { 0, 73, 53, 9, 23, 13, 24, 64, 50 }
    };
    s16 angles[2];
    Vector place, unused;
    s8 part, near;
    s32 i, next;
    s32 ratio;

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8360;
        i = 0;
        part = object;
        do {
            objects[part].flags |= 64;
            objects[part].hit_by |= 0x8080;
            objects[part].shape = 0;
            objects[part].radius = parts[i][6];
            objects[part].parent = parts[i][0];
            objects[part].model = parts[i][1];
            if (i) {
                objects[part].position.x = parts[i][2] << 16;
                objects[part].position.y = parts[i][3] << 16;
                objects[part].position.z = parts[i][4] << 16;
            }
            objects[part].turn_order = parts[i][5];
            objects[part].life = parts[i][7];
            objects[part].points = parts[i][8];
            i++;
            part = objects[part].after;
        } while (part >= 0);
        get_angles_to_player(&objects[object].position, angles);
        objects[object].angle.y = angles[0];
        objects[object].work[0] = 0;
        objects[object].work[1] = 0;
        objects[object].work[2] = 0;
        objects[object].work[4] = 0;
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        if (!objects[object].work[0]) {
            if (!(objects[object].age & 15)) {
                get_angles_to_player(&objects[object].position, angles);
                objects[object].work[4] = angles[0];
            }
            near = 0;
            if (abs(objects[object].position.x - player.position.x) < 0x2000000 && abs(objects[object].position.z - player.position.z) < 0x2000000) {
                if (objects[object].work[1] > 0)
                    objects[object].work[1]--;
                near = 1;
            } else if (objects[object].work[1] < 32)
                objects[object].work[1]++;
            objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[4], 512);
            if ((u16)objects[object].work[2] == 0xFFFF)
                objects[object].work[0] = -1;
        } else if (objects[object].work[1] < 32)
            objects[object].work[1]++;
        angles_to_vector(objects[object].angle.y, 0, objects[object].work[1] * 0x8000, &objects[object].speed);
        objects[object].speed.y = slMulFX(slSin(objects[object].work[3]), 0x20000);
        objects[object].work[3] += 1024;
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        if (!objects[object].life) {
            objects[object].number = 0;
            part = object;
            do {
                objects[part].argument = 0;
                part = objects[part].after;
            } while (part >= 0);
            scatter_object(object);
        } else {
            part = object;
            i = 0;
            for (object = objects[object].after; object >= 0; i++) {
                switch (objects[object].step) {
                case 0:
                    if (near) {
                        objects[object].matrix_flags |= 0x8080;
                        objects[object].step++;
                        objects[object].work[16] = objects[object].position.x >> 16;
                        objects[object].work[17] = objects[object].position.y >> 16;
                        objects[object].work[18] = objects[object].position.z >> 16;
                        objects[object].position.x = objects[object].matrix.place.x;
                        objects[object].position.y = objects[object].matrix.place.y;
                        objects[object].position.z = objects[object].matrix.place.z;
                        objects[object].angle.x = 0;
                        objects[object].angle.y = objects[part].angle.y;
                        objects[object].angle.z = objects[part].angle.z;
                        objects[object].work[0] = 0;
                        objects[object].work[1] = 16;
                        objects[object].work[6] = 0;
                        angles_to_vector(objects[object].angle.y, objects[object].angle.z, 0x100000, &objects[object].speed);
                    }
                    break;
                case 1:
                    switch (objects[object].work[0]) {
                    case 0:
                        objects[object].work[1]--;
                        if (!objects[object].work[1]) {
                            objects[object].work[0]++;
                            objects[object].work[1] = 64;
                            objects[object].work[2] = slRandom();
                            objects[object].work[3] = slRandom();
                            objects[object].work[4] = 5;
                            objects[object].speed.x = objects[object].position.x;
                            objects[object].speed.y = objects[object].position.y;
                            objects[object].speed.z = objects[object].position.z;
                        } else {
                            objects[object].position.x += objects[object].speed.x;
                            objects[object].position.y += objects[object].speed.y;
                            objects[object].position.z += objects[object].speed.z;
                        }
                        break;
                    case 1:
                        ratio = 64 - objects[object].work[1] << 10;
                        objects[object].position.x = slMulFX(ratio, slMulFX(slMulFX(slCos(objects[object].work[2]), slCos(objects[object].work[3])), 0xC00000) + player.position.x - objects[object].speed.x) + objects[object].speed.x;
                        objects[object].position.y = slMulFX(ratio, slMulFX(-slSin(objects[object].work[3]), 0xC00000) + player.position.y - objects[object].speed.y) + objects[object].speed.y;
                        objects[object].position.z = slMulFX(ratio, slMulFX(slMulFX(slSin(objects[object].work[2]), slCos(objects[object].work[3])), 0xC00000) + player.position.z - objects[object].speed.z) + objects[object].speed.z;
                        if (objects[object].position.y > 0)
                            objects[object].position.y = 0;
                        get_angles_to_player(&objects[object].position, angles);
                        objects[object].angle.y = turn_angle(objects[object].angle.y, angles[0], 2048);
                        objects[object].angle.z = turn_angle(objects[object].angle.z, angles[1], 2048);
                        objects[object].work[1]--;
                        if (!objects[object].work[1]) {
                            slPushUnitMatrix();
                            slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                            rotate_matrix(objects[object].turn_order, &objects[object].angle);
                            slTranslate(0x80000, 0, 0);
                            slGetTranslate(&place);
                            slPopMatrix();
                            new_shot(5, &place, 0x8018, objects[object].angle.y, objects[object].angle.z);
                            objects[object].work[4]--;
                            if (!objects[object].work[4]) {
                                objects[object].work[0] = 3;
                                objects[object].work[1] = 32;
                                objects[object].speed.x = objects[object].position.x;
                                objects[object].speed.y = objects[object].position.y;
                                objects[object].speed.z = objects[object].position.z;
                            } else {
                                objects[object].work[0]++;
                                objects[object].work[1] = 16;
                            }
                        }
                        break;
                    case 2:
                        objects[object].work[1]--;
                        if (!objects[object].work[1]) {
                            objects[object].work[0] = 1;
                            objects[object].work[1] = 64;
                            objects[object].work[2] = slRandom();
                            objects[object].work[3] = slRandom();
                            objects[object].speed.x = objects[object].position.x;
                            objects[object].speed.y = objects[object].position.y;
                            objects[object].speed.z = objects[object].position.z;
                        }
                        break;
                    case 3:
                        slPushUnitMatrix();
                        slTranslate(objects[part].position.x, objects[part].position.y, objects[part].position.z);
                        rotate_matrix(objects[part].turn_order, &objects[part].angle);
                        slTranslate(objects[object].work[16] << 16, objects[object].work[17] << 16, objects[object].work[18] << 16);
                        slGetTranslate(&place);
                        slPopMatrix();
                        ratio = 32 - objects[object].work[1] << 11;
                        objects[object].position.x = slMulFX(ratio, place.x - objects[object].speed.x) + objects[object].speed.x;
                        objects[object].position.y = slMulFX(ratio, place.y - objects[object].speed.y) + objects[object].speed.y;
                        objects[object].position.z = slMulFX(ratio, place.z - objects[object].speed.z) + objects[object].speed.z;
                        get_angles_to_player(&objects[object].position, angles);
                        objects[object].angle.y = turn_angle(objects[object].angle.y, objects[part].angle.y, 2048);
                        objects[object].angle.z = turn_angle(objects[object].angle.z, objects[part].angle.z, 2048);
                        objects[object].work[1]--;
                        if (!objects[object].work[1]) {
                            objects[object].step = -1;
                            objects[object].matrix_flags &= 0x7F7F;
                            objects[object].position.x = objects[object].work[16] << 16;
                            objects[object].position.y = objects[object].work[17] << 16;
                            objects[object].position.z = objects[object].work[18] << 16;
                            objects[object].angle.x = 0;
                            objects[object].angle.y = 0;
                            objects[object].angle.z = 0;
                            objects[part].work[2] |= 255 << i * 8;
                        }
                        break;
                    }
                    if (objects[object].step != -1) {
                        objects[object].angle.x += objects[object].work[6];
                        if (objects[object].work[6] < 0x1000)
                            objects[object].work[6] += 128;
                    }
                    break;
                }
                if (!objects[object].life) {
                    objects[part].work[2] |= 255 << i * 8;
                    next = objects[object].after;
                    objects[object].argument = 0x2006;
                    objects[object].work[3] = 16;
                    objects[object].work[4] = 16;
                    objects[object].work[5] = 16;
                    objects[object].work[11] = 16;
                    objects[object].work[12] = 16;
                    objects[object].work[13] = 16;
                    objects[object].number = 0;
                    remove_object_part(object, objects[object].index);
                    objects[object].after = -1;
                    explode_object(object);
                    object = next;
                } else
                    object = objects[object].after;
            }
        }
    }
}



