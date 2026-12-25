/* Stage objects */
#include "stage.h"

typedef struct { u16 f0; } Of_strength;
extern Object objects[112];
extern Player player;
extern s32 ship_object;
extern Of_strength strength;
extern s32 slDivFX(), slMulFX(), abs(), angles_between(), angles_to_vector(), check_far(), collide_with_map(), distance(), free_object_parts();
extern s32 get_angles_to_player(), new_shots_fan(), put_on_ground(), rotate_matrix(), scatter_object(), slCalcPoint(), slPopMatrix();
extern s32 slPushUnitMatrix(), slRandom(), slSin(), turn_angle(), explode_object(), shoot_if_seen();
extern void slLoadTranslate(), slGetTranslate(), slTranslate();
extern u32 slSquart();

void aim_at_ship_or_player(position2, x_y_z)
    Vector *position2;
    Vector *x_y_z;
{
    s32 object, dx, dz;

    if (ship_object >= 0) {
        object = ship_object;
        dx = objects[object].position.x - position2->x;
        if (dx < 0)
            dx = -dx;
        if (dx <= 0x3FFFFFF) {
            dz = objects[object].position.z - position2->z;
            if (dz < 0)
                dz = -dz;
            if (dz <= 0x3FFFFFF) {
                x_y_z->x = objects[object].position.x;
                x_y_z->y = objects[object].position.y;
                x_y_z->z = objects[object].position.z;
            } else {
                x_y_z->x = player.position.x;
                x_y_z->y = player.position.y;
                x_y_z->z = player.position.z;
            }
        } else {
            x_y_z->x = player.position.x;
            x_y_z->y = player.position.y;
            x_y_z->z = player.position.z;
        }
    } else {
        x_y_z->x = player.position.x;
        x_y_z->y = player.position.y;
        x_y_z->z = player.position.z;
    }
}

void robot_pose(s8 object, s16 pose, s16 time, s16 frame)
{
    s32 i = 0;
    s16 angles[4][6][3] = {{{0, 0, -4096}, {0, 0, 0}, {0, 0, 1365}, {0, 0, 1365}, {0, 11832, 7281}, {0, -8192, 5461}}, {{0, 0, -4096}, {0, 0, 0}, {0, 0, -10012}, {0, 0, -10012}, {0, 11832, 7281}, {0, -8192, 5461}}, {{0, 16384, 0}, {0, -8192, 0}, {0, 0, -4096}, {0, 0, 0}, {6371, -5461, 10012}, {0, 0, 0}}, {{0, 0, -8192}, {0, 0, 0}, {0, 0, 8192}, {0, 0, 8192}, {0, 11832, 7281}, {0, -8192, 5461}}};
    FIXED left;

    left = slDivFX(time << 16, frame << 16);
    left = 0x10000 - slMulFX(0x10000 - left, 0x10000 - left);
    do {
        objects[object].angle.x = objects[object].work[29] + (slMulFX(left, angles[pose][i][0] - objects[object].work[29] << 16) >> 16);
        objects[object].angle.y = objects[object].work[30] + (slMulFX(left, angles[pose][i][1] - objects[object].work[30] << 16) >> 16);
        objects[object].angle.z = objects[object].work[31] + (slMulFX(left, angles[pose][i][2] - objects[object].work[31] << 16) >> 16);
        if (!i) {
            objects[object].angle.x += objects[object].work[26];
            objects[object].angle.y += objects[object].work[27];
            objects[object].angle.z += objects[object].work[28];
        }
        if (frame == time) {
            objects[object].work[29] = angles[pose][i][0];
            objects[object].work[30] = angles[pose][i][1];
            objects[object].work[31] = angles[pose][i][2];
        }
        i++;
        object = objects[object].after;
    } while (object >= 0);
}

void obj_robot(s8 object)
{
    s16 parts[6][6] = {{0, 48, 0, 0, 0, 7}, {0, 49, 0, -14, 0, 15}, {0, 50, 0, -1, -6, 15}, {0, 51, 0, -1, 6, 15}, {1, 52, 0, -2, -15, 15}, {1, 53, 0, -1, 12, 15}};
    s16 frames[4] = {31, 15, 15, 31};
    s16 angles[2];
    Vector place, speed;
    s16 i, part, hit;
    s32 moved;

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8160;
        objects[object].hit_by |= 0x8080;
        put_on_ground(object);
        i = 0;
        part = object;
        do {
            objects[part].flags |= 64;
            objects[part].parent = parts[i][0];
            objects[part].model = parts[i][1];
            if (i) {
                objects[part].position.x = parts[i][2] << 16;
                objects[part].position.y = parts[i][3] << 16;
                objects[part].position.z = parts[i][4] << 16;
            }
            objects[part].turn_order = parts[i][5];
            objects[object].work[29] = 0;
            objects[object].work[30] = 0;
            objects[object].work[31] = 0;
            i++;
            part = objects[part].after;
        } while (part >= 0);
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].points = 50;
        objects[object].life = 256;
        objects[object].work[0] = 0;
        objects[object].work[1] = 0;
        objects[object].work[3] = 0;
        objects[object].work[4] = 0;
        objects[object].work[6] = 0;
        objects[object].work[8] = 0;
        objects[object].work[9] = 0;
        objects[object].work[10] = 0;
        objects[object].work[24] = 0x4000;
        objects[object].work[16] = 0;
        objects[object].work[17] = objects[object].position.x >> 16;
        objects[object].work[18] = objects[object].position.z >> 16;
        objects[object].work[26] = 0;
        objects[object].work[27] = 0;
        objects[object].work[28] = 0;
        robot_pose(object, 0, frames[objects[object].work[9]], frames[objects[object].work[9]]);
        objects[object].position.y -= 0x250000;
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        switch (objects[object].step) {
        case 0:
            if (!objects[object].work[8]) {
                objects[object].work[8] = 1;
                objects[object].work[9] ^= 3;
                objects[object].work[10] = 0;
            }
            place.x = objects[object].work[17] << 16;
            place.y = objects[object].position.y;
            place.z = objects[object].work[18] << 16;
            if (objects[object].work[1]) {
                if (!(--objects[object].work[1]))
                    if (!objects[object].work[16])
                        get_angles_to_player(&objects[object].position, &objects[object].work[2]);
                    else
                        angles_between(&objects[object].position, &place, &objects[object].work[2]);
            } else
                objects[object].work[1] = (slRandom() & 31) + 32;
            objects[object].work[27] = turn_angle(objects[object].work[27], objects[object].work[2], 1024);
            if (objects[object].work[4] <= 7)
                objects[object].work[4]++;
            objects[object].work[24] += 1024;
            objects[object].work[25] = slSin(objects[object].work[24]) >> 3;
            angles_to_vector(objects[object].work[27] + objects[object].work[25], 0, objects[object].work[4] << 16, &speed);
            objects[object].speed.x = speed.x;
            objects[object].speed.z = speed.z;
            hit = collide_with_map(&objects[object].position, &objects[object].speed, 32, 36);
            moved = slSquart((objects[object].speed.x >> 16) * (objects[object].speed.x >> 16) + (objects[object].speed.z >> 16) * (objects[object].speed.z >> 16));
            if ((moved && (u32)moved < objects[object].work[4] >> 2) || (hit & 15) == 15) {
                objects[object].step = 2;
                objects[object].speed.y = -0x100000;
                objects[object].work[8] = 1;
                objects[object].work[9] = 1;
                objects[object].work[10] = 0;
            } else {
                if (hit < 0 && (hit & 15) != 15)
                    objects[object].speed.y += 0x8000;
                if (!objects[object].work[16]) {
                    if (distance(&objects[object].position, &place) > 0x3000000)
                        objects[object].work[16] = 1;
                } else if (distance(&objects[object].position, &place) <= 0x3FFFFF)
                    objects[object].work[16] = 0;
                if (objects[object].work[6]) {
                    if (!(--objects[object].work[6]))
                        if (abs(objects[object].position.x - player.position.x) < 0x1000000 && abs(objects[object].position.z - player.position.z) < 0x1000000) {
                            objects[object].step++;
                            objects[object].work[0] = 0;
                            objects[object].work[1] = 32;
                            objects[object].work[8] = 1;
                            objects[object].work[9] = 2;
                            objects[object].work[10] = 0;
                        }
                } else
                    objects[object].work[6] = (slRandom() & 31) + 32;
            }
            break;
        case 1:
            switch (objects[object].work[0]) {
            case 0:
                if (objects[object].work[4] > 0)
                    objects[object].work[4]--;
                get_angles_to_player(&objects[object].position, angles);
                objects[object].work[27] = turn_angle(objects[object].work[27], angles[0], 2048);
                if (!(--objects[object].work[1])) {
                    objects[object].work[0]++;
                    objects[object].work[6] = 3;
                }
                break;
            case 1:
                if (objects[object].work[6])
                    if (!(objects[object].age & 3)) {
                        slPushUnitMatrix();
                        slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                        rotate_matrix(objects[object].turn_order, &objects[object].angle);
                        slCalcPoint(-0xC0000, -0x100000, -0x400000, &place);
                        slPopMatrix();
                        new_shots_fan(0, &place, 0x8000, objects[object].angle.y - 0x4000, 0, 3);
                        if (!(--objects[object].work[6]))
                            objects[object].work[0]++;
                    }
                break;
            default:
                objects[object].step = 0;
                objects[object].work[0] = 0;
                objects[object].work[1] = 1;
                objects[object].work[8] = 1;
                objects[object].work[9] = 0;
                objects[object].work[10] = 0;
                break;
            }
            angles_to_vector(objects[object].work[27] + objects[object].work[25], 0, objects[object].work[4] << 16, &speed);
            objects[object].speed.x = speed.x;
            objects[object].speed.z = speed.z;
            collide_with_map(&objects[object].position, &objects[object].speed, 32, 36);
            break;
        case 2:
            angles_to_vector(objects[object].work[27] + objects[object].work[25], 0, objects[object].work[4] << 16, &speed);
            objects[object].speed.x = speed.x;
            objects[object].speed.z = speed.z;
            hit = collide_with_map(&objects[object].position, &objects[object].speed, 32, 36);
            slSquart((objects[object].speed.x >> 16) * (objects[object].speed.x >> 16) + (objects[object].speed.z >> 16) * (objects[object].speed.z >> 16));
            if (hit < 0)
                objects[object].speed.y += 0x8000;
            if (hit >= 0 && (hit & 15) != 15) {
                objects[object].step = 0;
                objects[object].speed.y = 0;
                objects[object].work[1] = 1;
                objects[object].work[8] = 1;
                objects[object].work[9] = 0;
                objects[object].work[10] = 0;
                objects[object].work[4] = 0;
            }
            break;
        }
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        if (objects[object].work[8]) {
            robot_pose(object, objects[object].work[9], frames[objects[object].work[9]], objects[object].work[10]);
            objects[object].work[10]++;
            if (objects[object].work[10] > frames[objects[object].work[9]]) {
                objects[object].work[8] = 0;
                objects[object].work[10] = 0;
            }
        } else {
            objects[object].angle.x = objects[object].work[26] + objects[object].work[29];
            objects[object].angle.y = objects[object].work[27] + objects[object].work[30];
            objects[object].angle.z = objects[object].work[28] + objects[object].work[31];
        }
        if (!objects[object].life) {
            objects[object].number = 0;
            part = object;
            do {
                objects[part].argument = 0x2000;
                part = objects[part].after;
            } while (part >= 0);
            scatter_object(object);
        }
    }
}

void obj_floating_gun(s8 object)
{
    s16 values[2];
    u8 values2[12];

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7CC0;
        objects[object].hit_by |= -32640;
        objects[object].shape = 0;
        objects[object].radius = 48;
        objects[object].turn_order = 7;
        objects[object].model = 70;
        objects[object].points = 10;
        objects[object].life = 128;
        if (objects[object].argument < 0)
            objects[object].position.y = -0x2000000 - (slRandom() & 511) * 0x10000;
        objects[object].position.y = -0x2000000;
        objects[object].work[0] = slRandom();
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        objects[object].position.y += slMulFX(slSin(objects[object].work[0]), 0x10000);
        objects[object].work[0] += 1024;
        if (!(objects[object].age & 3)) {
            aim_at_ship_or_player(&objects[object].position, values2);
            angles_between(&objects[object].position, values2, values);
            objects[object].work[2] = values[0];
            objects[object].work[3] = values[1];
        }
        objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], 512);
        objects[object].angle.z = turn_angle(objects[object].angle.z, objects[object].work[3], 512);
        if (!(objects[object].age & 7) && slRandom() < (strength.f0 >> 2) + 2048) {
            slPushUnitMatrix();
            slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
            rotate_matrix(7, &objects[object].angle);
            slTranslate(0x280000, 0, 0);
            slGetTranslate(values2);
            shoot_if_seen(object, 3, values2, 0x8014, objects[object].angle.y, objects[object].angle.z);
            slPopMatrix();
        }
        if (!objects[object].life) {
            objects[object].number = 0;
            objects[object].argument = 9;
            objects[object].work[0] = 0;
            objects[object].work[1] = -0x4000;
            objects[object].work[2] = 8;
            explode_object(object);
        }
    }
}
