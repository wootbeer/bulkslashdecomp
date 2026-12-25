/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct { s16 parent, model; s16 x, y, z; s16 turn_order; s16 middle_x, middle_y, middle_z; s16 shape, radius, height; s16 kind; } BossPart;
extern Object objects[];
extern Target targets[16];
extern s8 object_destroyed[];
extern s32 new_object();
extern s32 slRandom();
extern s32 remove_object_part();
extern s32 scatter_object();
extern s32 free_objects_from_kind();
extern s32 free_object_parts();
extern s32 clear_shots();
extern s32 slSin();
extern s32 slMulFX();
extern s32 slDivFX();
extern s32 turn_angle_smooth();
extern s32 distance_to_player();
extern void boss_7_3_animate();
extern void boss_7_3_tail_task();
extern s32 get_angles_to_player();
extern s32 angles_to_vector();
extern void boss_7_3_fold();
extern s32 draw_gauge();
extern s32 clear_gauge();
extern s32 slPushUnitMatrix();
extern s32 slPopMatrix();
extern void slTranslate();
extern s32 slCalcPoint();
extern s32 rotate_matrix();
void obj_boss_7_3(s8 object)
{
    BossPart parts[23] = {
        { 0, 96, 0, 0, 0, 7, 0, 0, 0, 0, 64, 0, 0 },
        { 0, 97, 12, -26, -13, 15, 0, 0, 0, -1, 256, 0, 0 },
        { 1, 98, -4, -11, -48, 15, 0, 0, 0, -1, 256, 0, 0 },
        { 2, 99, 0, 41, 0, 15, 0, 0, 0, -1, 256, 0, 2 },
        { 0, 100, 12, -26, 13, 15, 0, 0, 0, -1, 256, 0, 0 },
        { 4, 101, -4, -11, 48, 15, 0, 0, 0, -1, 256, 0, 0 },
        { 5, 102, 0, 41, 0, 15, 0, 0, 0, -1, 256, 0, 3 },
        { 0, 103, 8, 55, 0, 7, 0, 10, 0, -1, 256, 0, 1 },
        { 7, 103, 0, 48, 0, 7, 0, 10, 0, -1, 256, 0, 1 },
        { 8, 103, 0, 48, 0, 7, 0, 10, 0, -1, 256, 0, 1 },
        { 9, 103, 0, 48, 0, 7, 0, 10, 0, -1, 256, 0, 1 },
        { 10, 103, 0, 48, 0, 7, 0, 10, 0, -1, 256, 0, 1 },
        { 11, 103, 0, 48, 0, 7, 0, 10, 0, -1, 256, 0, 1 },
        { 12, 103, 0, 48, 0, 7, 0, 10, 0, -1, 256, 0, 1 },
        { 13, 103, 0, 48, 0, 7, 0, 10, 0, -1, 256, 0, 1 },
        { 14, 103, 0, 48, 0, 7, 0, 10, 0, -1, 256, 0, 1 },
        { 15, 103, 0, 48, 0, 7, 0, 10, 0, -1, 256, 0, 1 },
        { 16, 103, 0, 48, 0, 7, 0, 10, 0, -1, 256, 0, 1 },
        { 17, 103, 0, 48, 0, 7, 0, 10, 0, -1, 256, 0, 1 },
        { 18, 103, 0, 48, 0, 7, 0, 10, 0, -1, 256, 0, 1 },
        { 19, 103, 0, 48, 0, 7, 0, 10, 0, -1, 256, 0, 1 },
        { 20, 103, 0, 48, 0, 7, 0, 10, 0, -1, 256, 0, 1 },
        { 21, 104, 0, 48, 0, 7, 0, 10, 0, -1, 256, 0, 1 }
    };
    Vector place;
    ANGLE angles[2];
    Gauge gauge;
    s16 part, i;
    FIXED distance;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7EA0;
        part = object;
        i = 0;
        while (part >= 0) {
            objects[part].flags |= 112;
            if (parts[i].shape >= 0) {
                objects[part].shape = parts[i].shape;
                objects[part].radius = parts[i].radius;
                objects[part].height = parts[i].height;
                objects[part].life = -1;
            } else {
                objects[part].shape = 0;
                objects[part].radius = parts[i].radius;
                objects[part].height = parts[i].height;
                objects[part].life = 0;
            }
            objects[part].middle.x = parts[i].middle_x;
            objects[part].middle.y = parts[i].middle_y;
            objects[part].middle.z = parts[i].middle_z;
            if (i) {
                objects[part].position.x = objects[part].speed.x = parts[i].x << 16;
                objects[part].position.y = objects[part].speed.y = parts[i].y << 16;
                objects[part].position.z = objects[part].speed.z = parts[i].z << 16;
            }
            objects[part].model = parts[i].model;
            objects[part].turn_order = parts[i].turn_order;
            objects[part].parent = parts[i].parent;
            objects[part].damage = 256;
            switch (parts[i].kind) {
            case 1:
                objects[part].matrix_flags |= 128;
                break;
            case 2:
                objects[object].work[30] = part;
                break;
            case 3:
                objects[object].work[31] = part;
                break;
            }
            i++;
            part = objects[part].after;
        }
        objects[object].points = 5000;
        objects[object].life = 1024;
        objects[object].work[1] = 64;
        objects[object].work[2] = 0x4000;
        objects[object].work[4] = slRandom();
        objects[object].work[5] = 256;
        objects[object].work[6] = 0;
        objects[object].work[9] = 0;
        objects[object].work[17] = 0;
        objects[object].work[18] = 0;
        objects[object].work[19] = 1;
        objects[object].position.y = -0xC00000;
        boss_7_3_animate(object);
        boss_7_3_tail_task(object);
        objects[object].step = 1;
        objects[object].hit_by |= -0x7F80;
        for (part = 0; part < 16; part++)
            targets[part].on = 0;
        return;
    }
    switch (objects[object].step) {
    case 0:
        boss_7_3_fold(object, objects[object].work[0], objects[object].work[2]);
        objects[object].work[0] += 2048;
        if (objects[object].work[2] > 0)
            objects[object].work[2] -= 256;
        if (!--objects[object].work[1]) {
            objects[object].hit_by |= -0x7F80;
            objects[object].step++;
            i = 0;
            part = object;
            while (part >= 0) {
                objects[part].scale.x = objects[part].scale.y = objects[part].scale.z = 0x10000;
                if (i) {
                    objects[part].position.x = objects[part].speed.x;
                    objects[part].position.y = objects[part].speed.y;
                    objects[part].position.z = objects[part].speed.z;
                }
                part = objects[part].after;
            }
        }
        return;
    case 1:
        get_angles_to_player(&objects[object].position, angles);
        objects[object].angle.y = turn_angle_smooth(objects[object].angle.y, angles[0]);
        if (objects[object].work[9]) {
            objects[object].work[9]--;
            if (!objects[object].work[9]) {
                distance = distance_to_player(&objects[object].position);
                if (distance < 0x2000000) {
                    if (distance < 0x1000000)
                        objects[object].step = 2;
                    else if (slRandom() < 0x4000)
                        objects[object].step = 2;
                    else
                        objects[object].step = 3;
                } else {
                    if (slRandom() < 0x2000)
                        objects[object].step = 3;
                    else
                        objects[object].step = 4;
                }
                objects[object].work[0] = 0;
            }
        } else
            objects[object].work[9] = (slRandom() & 31) + 32;
        break;
    case 2:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            objects[object].work[1] = 16;
            objects[object].work[16] = -0x7FFF;
            objects[object].work[17] = 1;
            objects[object].work[19] = 4;
            objects[object].work[2] = objects[object].angle.y - 0x2000;
            break;
        case 1:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[16] = -0x7FFF;
                objects[object].work[17]++;
                objects[object].work[19] = 3;
            }
            objects[object].angle.y = turn_angle_smooth(objects[object].angle.y, objects[object].work[2]);
            break;
        case 2:
            if (objects[object].work[18] > 31) {
                objects[object].work[0]++;
                objects[object].work[16] = -0x7FFF;
                objects[object].work[17] = 0;
                objects[object].work[19] = 1;
            }
            new_object(60, &objects[object].position, objects[object].work[30], 1);
            objects[object].angle.y += 1536;
            break;
        default:
            if (objects[object].work[18] > 8) {
                objects[object].step = 1;
                objects[object].work[16] = 0;
            }
            break;
        }
        break;
    case 3:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            objects[object].work[1] = 16;
            objects[object].work[16] = -0x7FFF;
            objects[object].work[17] = 4;
            objects[object].work[19] = 2;
            objects[object].speed.x = objects[object].speed.z = 0;
            objects[object].speed.y = -0x180000;
            break;
        case 1:
            get_angles_to_player(&objects[object].position, angles);
            objects[object].angle.y = turn_angle_smooth(objects[object].angle.y, angles[0]);
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[16] = -0x7FFF;
                objects[object].work[17]++;
                objects[object].work[19] = 2;
            }
            objects[object].speed.y += 0x20000;
            break;
        case 2:
            if (objects[object].position.y + objects[object].speed.y > -0x400000) {
                objects[object].position.y = -0x400000;
                objects[object].speed.y = 0;
                objects[object].work[0]++;
                objects[object].work[1] = 32;
                objects[object].work[2] = 8;
                slPushUnitMatrix();
                slTranslate(objects[object].position.x, 0, objects[object].position.z);
                rotate_matrix(objects[object].turn_order, &objects[object].angle);
                slCalcPoint(0x1400000, 0, 0, &place);
                slPopMatrix();
                new_object(58, &place, 0, 1);
            } else
                objects[object].speed.y += 0x20000;
            break;
        case 3:
            if (objects[object].work[2] && !(objects[object].age & 1)) {
                slPushUnitMatrix();
                slTranslate(objects[object].position.x, 0, objects[object].position.z);
                rotate_matrix(objects[object].turn_order, &objects[object].angle);
                slCalcPoint(0x1400000, 0, 0, &place);
                slPopMatrix();
                part = new_object(59, &place, 0, 1);
                if (part >= 0)
                    objects[part].angle.y = objects[object].angle.y;
                objects[object].work[2]--;
            }
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[16] = -0x7FFF;
                objects[object].work[17] = 0;
                objects[object].work[19] = 1;
                objects[object].speed.y = -0x80000;
            }
            break;
        default:
            if (objects[object].position.y + objects[object].speed.y < -0xC00000) {
                objects[object].position.y = -0x800000;
                objects[object].speed.y = 0;
                objects[object].step = 1;
                objects[object].work[16] = 0;
                objects[object].work[24] = 0;
            }
            break;
        }
        break;
    case 4:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            objects[object].work[16] = -0x7FFF;
            objects[object].work[17] = 6;
            objects[object].work[19] = 4;
            break;
        case 1:
            if (objects[object].work[18] > 31) {
                objects[object].work[0]++;
                objects[object].work[1] = 8;
                part = new_object(57, &objects[object].position, objects[object].work[31], 1);
                if (part >= 0)
                    objects[part].work[31] = objects[object].angle.y;
            }
            break;
        case 2:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 8;
                objects[object].work[16] = -0x7FFF;
                objects[object].work[17]++;
                objects[object].work[19] = 8;
            }
            get_angles_to_player(&objects[object].position, angles);
            objects[object].angle.y = turn_angle_smooth(objects[object].angle.y, angles[0]);
            break;
        case 3:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 32;
                objects[object].work[16] = -0x7FFF;
                objects[object].work[17] = 0;
                objects[object].work[19] = 1;
            }
            break;
        default:
            if (objects[object].work[18] > 8) {
                objects[object].step = 1;
                objects[object].work[16] = 0;
            }
            break;
        }
        break;
    default:
        switch (objects[object].work[0]) {
        case 0:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 22;
            }
            break;
        case 1:
            if (!(objects[object].age & 1)) {
                part = remove_object_part(object, objects[object].work[1]);
                objects[part].turn_order = 0;
                scatter_object(part);
                if (!--objects[object].work[1]) {
                    objects[object].work[0]++;
                    objects[object].work[1] = 48;
                }
            }
            break;
        case 2:
            if (!--objects[object].work[1]) {
                for (i = 0; i < 16; i++) {
                    part = new_object(15, &objects[object].position, (slRandom() & 0x3000) | 0x8002, 1);
                    if (part >= 0) {
                        objects[part].work[3] = 128;
                        objects[part].work[4] = 128;
                        objects[part].work[5] = 128;
                        objects[part].sprite_scale = 0x20000;
                    }
                }
                free_object_parts(object);
                object_destroyed[0] = 0;
                gauge.column = 10;
                gauge.row = 2;
                gauge.length = 19;
                clear_gauge(gauge);
                place.x = objects[object].position.x;
                place.y = -0x100000;
                place.z = objects[object].position.z;
                new_object(24, &place, 3, 0);
                return;
            }
            break;
        }
        if (objects[object].work[0] < 2) {
            if (!(objects[object].age & 1)) {
                part = new_object(15, &objects[object].matrix.place, 0x8003, 1);
                if (part >= 0) {
                    objects[part].sprite_scale = 0x20000;
                    objects[part].work[0] = 0;
                    objects[part].work[1] = objects[object].angle.z + 0x4000;
                    objects[part].work[2] = 16;
                    objects[part].work[3] = 32;
                    objects[part].work[4] = 32;
                    objects[part].work[5] = 32;
                }
            }
            if (!(objects[object].age & 3)) {
                part = new_object(15, &objects[object].matrix.place, 0xB002, 1);
                if (part >= 0) {
                    objects[part].sprite_scale = 0x20000;
                    objects[part].work[3] = 64;
                    objects[part].work[4] = 64;
                    objects[part].work[5] = 64;
                }
            }
            objects[object].position.x = slMulFX(0x80000, slRandom()) + objects[object].speed.x - 0x40000;
            objects[object].position.y = slMulFX(0x80000, slRandom()) + objects[object].speed.y - 0x40000;
            objects[object].position.z = slMulFX(0x80000, slRandom()) + objects[object].speed.z - 0x40000;
        }
        return;
    }
    if (objects[object].step != 3) {
        objects[object].work[4] += objects[object].work[5];
        angles_to_vector(objects[object].work[4], 0, 0x80000, &objects[object].speed);
        place.x = objects[object].position.x + objects[object].speed.x;
        place.z = objects[object].position.z + objects[object].speed.z;
        if (place.x < 0x1A600000 || place.x > 0x1DA00000 || place.z < 0x1A600000 || place.z > 0x1DA00000) {
            objects[object].work[4] -= 0x8000;
            angles_to_vector(objects[object].work[4], 0, 0x80000, &objects[object].speed);
        } else if (slRandom() < 2048)
            objects[object].work[4] = slRandom();
        objects[object].work[24] += 1024;
        objects[object].position.y = (slSin(objects[object].work[24]) >> 10 << 16) - 0xC00000;
    }
    objects[object].position.x += objects[object].speed.x;
    objects[object].position.y += objects[object].speed.y;
    objects[object].position.z += objects[object].speed.z;
    if (objects[object].work[16]) {
        if (objects[object].work[16] < 0) {
            objects[object].work[16] &= 0x7FFF;
            objects[object].work[18] = 0;
        } else if ((objects[object].work[19] > 0 && objects[object].work[18] < 32) || (objects[object].work[19] < 0 && objects[object].work[18] > 0))
            objects[object].work[18] += objects[object].work[19];
        boss_7_3_animate(object);
    } else {
        objects[object].work[18] += objects[object].work[19];
        boss_7_3_animate(object);
        if ((objects[object].work[19] < 0 && objects[object].work[18] == 16) || (objects[object].work[19] > 0 && objects[object].work[18] == 32))
            objects[object].work[19] = -objects[object].work[19];
    }
    gauge.column = 10;
    gauge.row = 2;
    gauge.length = 19;
    gauge.color = 0;
    gauge.amount = slDivFX(0x4000000, objects[object].life << 16);
    draw_gauge(gauge);
    if (!objects[object].life && objects[object].step >= 0) {
        objects[object].step = -1;
        objects[object].work[0] = 0;
        objects[object].work[1] = 64;
        free_objects_from_kind(57);
        clear_shots();
        part = object;
        while (part >= 0) {
            objects[part].hit_by &= 0x7F7F;
            part = objects[part].after;
        }
        objects[object].speed.x = objects[object].position.x;
        objects[object].speed.y = objects[object].position.y;
        objects[object].speed.z = objects[object].position.z;
    }
    boss_7_3_tail_task(object);
}


