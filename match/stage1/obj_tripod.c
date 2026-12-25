/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 turn_angle_limited();
extern s32 turn_angle();
extern u32 slSquart();
extern s32 slSin();
extern s32 slRandom();
extern s32 slPushUnitMatrix();
extern s32 slPopMatrix();
extern s32 slMulFX();
extern void slLoadTranslate();
extern s32 slDivFX();
extern s32 slCos();
extern s32 slCalcPoint();
extern s32 scatter_object();
extern s32 rotate_matrix();
extern s32 new_shot();
extern s32 new_object();
extern s32 get_ground_type();
extern s32 get_angles_to_player();
extern s32 free_object_parts();
extern s32 distance();
extern s32 collide_with_map();
extern s32 check_far();
extern s32 angles_to_vector();
extern s32 angles_between();
extern Player player;
extern Object objects[112];
extern u16 strength;
void obj_tripod(s8 number)
{
    Vector target, point, feet[3];
    struct { s16 model; u8 damage_type, shape; u16 radius, height; } shapes[6] = {
        { 59, 0, 1, 12, 56 }, { 59, 0, 1, 12, 56 }, { 59, 0, 1, 12, 56 },
        { 58, 0, 1, 6, 24 }, { 58, 0, 1, 6, 24 }, { 58, 0, 1, 6, 24 }
    };
    s16 hips[3][3] = { { 16, 24, 0 }, { -8, 24, 10 }, { -8, 24, -10 } };
    ANGLE angles[2];
    Vector speed;
    s16 part, i, smoke, swing;
    s32 length, gap, angle;

    if (objects[number].flags > 0) {
        objects[number].flags |= 0x8140;
        objects[number].hit_by |= 0x8080;
        objects[number].shape = 0;
        objects[number].radius = 32;
        objects[number].turn_order = 7;
        objects[number].model = 57;
        objects[number].points = 100;
        objects[number].life = 512;
        objects[number].work[16] = 0;
        objects[number].work[17] = 1;
        objects[number].position.y = -0xA00000;
        objects[number].work[28] = 0;
        objects[number].work[29] = objects[number].position.x >> 16;
        objects[number].work[30] = objects[number].position.y >> 16;
        objects[number].work[31] = objects[number].position.z >> 16;
        angles_to_vector(objects[number].angle.y, 0, 0x40000, &objects[number].speed);
        part = objects[number].after;
        i = 0;
        do {
            objects[part].matrix_flags |= 0x8080;
            objects[part].hit_by |= 0x8080;
            objects[part].shape = shapes[i].shape;
            objects[part].radius = shapes[i].radius;
            objects[part].height = shapes[i].height;
            objects[part].turn_order = 7;
            objects[part].model = shapes[i].model;
            objects[part].life = -1;
            i++;
            part = objects[part].after;
        } while (part >= 0);
    }
    if (check_far(&objects[number].position) < 0)
        free_object_parts(number);
    switch (objects[number].step) {
    case 0:
        target.x = objects[number].work[29] << 16;
        target.y = objects[number].position.y;
        target.z = objects[number].work[31] << 16;
        if (objects[number].work[1]) {
            if (!--objects[number].work[1]) {
                if (!objects[number].work[28])
                    get_angles_to_player(&objects[number].position, angles);
                else
                    angles_between(&objects[number].position, &target, angles);
                objects[number].work[1] = 32;
                objects[number].work[2] = angles[0];
                objects[number].step++;
                objects[number].work[17] = 2;
            }
        } else
            objects[number].work[1] = (slRandom() & 31) + 32;
        speed.x = objects[number].speed.x;
        speed.y = objects[number].speed.y;
        speed.z = objects[number].speed.z;
        point.x = objects[number].position.x;
        point.y = objects[number].position.y + 0x500000;
        point.z = objects[number].position.z;
        collide_with_map(&point, &speed, 64, 80);
        if (slSquart((speed.x >> 16) * (speed.x >> 16) + (speed.z >> 16) * (speed.z >> 16)) < 2) {
            objects[number].work[1] = 32;
            objects[number].work[2] = slRandom();
            objects[number].step++;
            objects[number].work[17] = 2;
        }
        objects[number].position.x += speed.x;
        objects[number].position.y += speed.y;
        objects[number].position.z += speed.z;
        if (!objects[number].work[28]) {
            if (distance(&objects[number].position, &target) > 0x3000000)
                objects[number].work[28] = 1;
        } else {
            if (distance(&objects[number].position, &target) < 0x400000)
                objects[number].work[28] = 0;
        }
        break;
    case 1:
        angles[0] = turn_angle(objects[number].angle.y, objects[number].work[2], 512);
        if (!--objects[number].work[1] || angles[0] == objects[number].work[2]) {
            objects[number].step = 0;
            objects[number].work[1] = 0;
            objects[number].work[17] = 1;
            angles_to_vector(objects[number].angle.y, 0, 0x40000, &objects[number].speed);
        }
        objects[number].angle.y = angles[0];
        break;
    }
    if (objects[number].work[9]) {
        if (!--objects[number].work[9]) {
            gap = objects[number].position.x - player.position.x;
            if (gap < 0)
                gap = -gap;
            if (gap < 0x2000000) {
                gap = objects[number].position.z - player.position.z;
                if (gap < 0)
                    gap = -gap;
                if (gap < 0x2000000)
                    objects[number].work[8] = 8;
            }
        }
    } else
        objects[number].work[9] = (slRandom() & 63) + 64;
    if (objects[number].work[8] && !(objects[number].age & 3)) {
        slPushUnitMatrix();
        slLoadTranslate(objects[number].position.x, objects[number].position.y, objects[number].position.z);
        rotate_matrix(objects[number].turn_order, &objects[number].angle);
        slCalcPoint(0x300000, 0, 0, &point);
        slPopMatrix();
        if (strength < 0x4000)
            new_shot(5, &point, 0x8018, objects[number].angle.y + (slCos((s16)(objects[number].work[8] << 15)) >> 5), objects[number].angle.z + (slSin((s16)(objects[number].work[8] << 15)) >> 5));
        else {
            for (i = 0; i < 3; i++)
                new_shot(5, &point, 0x8018, objects[number].angle.y + (slCos((s16)(i * 0x5555 + (objects[number].work[8] << 15))) >> 5), objects[number].angle.z + (slSin((s16)(i * 0x5555 + (objects[number].work[8] << 15))) >> 5));
        }
        objects[number].work[8]--;
    }
    get_angles_to_player(&objects[number].position, angles);
    objects[number].angle.z = turn_angle_limited(objects[number].angle.z, angles[1], 512, 0x3000);
    objects[number].work[16] = objects[number].work[16] + objects[number].work[17] & 31;
    if (!objects[number].life) {
        objects[number].number = 0;
        objects[number].argument = 0;
        objects[number].turn_order = 0;
        objects[number].work[14] = 2;
        if (objects[number].hit < 0)
            objects[number].argument = 128;
        else
            objects[number].argument = 0;
        i = 0;
        part = objects[number].after;
        do {
            objects[part].turn_order = 0;
            objects[part].argument = i << 4 | 0x1000;
            i++;
            part = objects[part].after;
        } while (part >= 0);
        scatter_object(number);
        return;
    }
    part = number;
    slPushUnitMatrix();
    slLoadTranslate(objects[number].position.x, objects[number].position.y, objects[number].position.z);
    rotate_matrix(objects[number].turn_order, &objects[number].angle);
    number = objects[number].after;
    for (i = 0; i < 3; i++) {
        objects[number].angle.y = objects[part].angle.y + i * 0x5555;
        swing = (objects[part].work[16] << 11) + i * 0x5555;
        point.x = slMulFX(slCos((s16)(i * 0x5555)), 0x400000) - slMulFX(slSin(swing), 0x200000);
        point.z = slMulFX(slSin((s16)(i * 0x5555)), 0x400000);
        slCalcPoint(point.x, 0, point.z, &objects[number].position);
        if (get_ground_type(&objects[number].position) < 0) {
            if (!objects[number].step) {
                objects[number].step = 1;
                objects[number].hidden = -1;
                objects[number].position.y = 0;
                smoke = new_object(15, &objects[number].position, 0xC000, 1);
                if (smoke >= 0)
                    objects[smoke].sprite_scale = 0x40000;
            }
        } else {
            if (objects[number].step) {
                objects[number].step = 0;
                objects[number].hidden = 0;
                objects[number].position.y = 0;
                smoke = new_object(15, &objects[number].position, 0xC000, 1);
                if (smoke >= 0)
                    objects[smoke].sprite_scale = 0x40000;
            }
        }
        if (!objects[number].step) {
            angle = swing - 0x4000;
            if ((u16)angle < 0x8000)
                objects[number].position.y = slMulFX(slSin((s16)angle), -0x200000) - 0x380000;
            else
                objects[number].position.y = -0x380000;
        } else {
            if (!(objects[part].age & 7)) {
                objects[number].position.y = 0;
                smoke = new_object(15, &objects[number].position, 0xC000, 1);
                if (smoke >= 0)
                    objects[smoke].sprite_scale = 0x30000;
            }
            objects[number].position.y = 0x380000;
        }
        feet[i].x = objects[number].position.x;
        feet[i].y = objects[number].position.y - 0x380000;
        feet[i].z = objects[number].position.z;
        number = objects[number].after;
    }
    for (i = 0; i < 3; i++) {
        slCalcPoint(hips[i][0] << 16, hips[i][1] << 16, hips[i][2] << 16, &point);
        angles_between(&point, &feet[i], angles);
        objects[number].angle.y = angles[0];
        objects[number].angle.z = angles[1] + 0x4000;
        objects[number].position.x = point.x + feet[i].x >> 1;
        objects[number].position.y = point.y + feet[i].y >> 1;
        objects[number].position.z = point.z + feet[i].z >> 1;
        length = distance(&feet[i], &point);
        objects[number].scale.y = slDivFX(0x300000, length);
        objects[number].height = (length >> 1) >> 16;
        number = objects[number].after;
    }
    slPopMatrix();
}





