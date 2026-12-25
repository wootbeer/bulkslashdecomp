/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Object objects[];
extern Player player;
extern s8 object_destroyed[];
extern u16 strength;
extern s32 new_object();
extern s32 slRandom();
extern s32 free_objects_from_kind();
extern s32 clear_shots();
extern s32 slSin();
extern s32 slCos();
extern s32 slMulFX();
extern s32 slDivFX();
extern s32 turn_angle();
extern s32 get_angles_to_player();
extern s32 angles_between();
extern s32 angles_to_vector();
extern s32 distance();
extern s32 new_shot();
extern s32 new_shots_fan();
extern s32 shoot_last_boss_snake();
extern s32 slow_down();
extern s32 stop_at_last_room();
extern s32 draw_gauge();
extern s32 say_line();
extern s32 music_fade_out();
extern s32 rotate_matrix();
extern s32 slPushUnitMatrix();
extern s32 slPopMatrix();
extern s32 slCalcPoint();
extern void slTranslate();
extern void slRotY();
extern void slLoadTranslate();
void last_boss_move(s8 object)
{
    Vector place;
    ANGLE angles[2];
    Gauge gauge;
    s16 part, i, row, first;
    FIXED range;

    if (objects[object].step >= 0) {
        if (!objects[object].work[6]) {
            if (objects[object].work[7]) {
                if (!--objects[object].work[7]) {
                    angles[0] = player.yaw - 0x4000;
                    slPushUnitMatrix();
                    slTranslate(player.position.x, player.position.y, player.position.z);
                    slRotY(angles[0]);
                    slCalcPoint(0x2000000, 0, 0, &place);
                    slPopMatrix();
                    stop_at_last_room(&objects[object].position, &place, &place);
                    range = distance(&objects[object].position, &place) >> 4;
                    angles_between(&objects[object].position, &place, angles);
                    angles_to_vector(angles[0], 0, range, &objects[object].speed);
                } else
                    slow_down(object, 0x8000);
            } else
                objects[object].work[7] = (slRandom() & 7) + 8;
        } else
            slow_down(object, 0x8000);
        place.x = objects[object].position.x + objects[object].speed.x;
        place.y = objects[object].position.y + objects[object].speed.y;
        place.z = objects[object].position.z + objects[object].speed.z;
        if (place.x < 0x22A00000 && objects[object].speed.x < 0)
            objects[object].speed.x = -objects[object].speed.x;
        if (place.x > 0x25600000 && objects[object].speed.x > 0)
            objects[object].speed.x = -objects[object].speed.x;
        if (place.z < 0x1AA00000 && objects[object].speed.z < 0)
            objects[object].speed.z = -objects[object].speed.z;
        if (place.z > 0x1D600000 && objects[object].speed.z > 0)
            objects[object].speed.z = -objects[object].speed.z;
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        if (!objects[object].work[8]) {
            if (objects[object].work[10]) {
                if (objects[object].work[5] && !(objects[object].age & 3)) {
                    if (objects[object].work[5] & 1)
                        shoot_last_boss_snake(&objects[object].position, objects[object].angle.y + 0x6000, (objects[object].work[5] - 4) * 0x3000);
                    else
                        shoot_last_boss_snake(&objects[object].position, objects[object].angle.y - 0x6000, (objects[object].work[5] - 4) * 0x3000);
                    objects[object].work[5]--;
                }
            } else {
                if (objects[object].work[5] && !(objects[object].age & 3)) {
                    slPushUnitMatrix();
                    slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                    rotate_matrix(objects[object].turn_order, &objects[object].angle);
                    slCalcPoint(0xC00000, 0x180000, 0, &place);
                    for (i = 0; i < 3; i++)
                        new_shot(5, &place, 0x8018, objects[object].angle.y + (slCos((s16)(i * 0x5555 + (objects[object].work[5] << 15))) >> 5),
                            objects[object].angle.z + (slSin((s16)(i * 0x5555 + (objects[object].work[5] << 15))) >> 5));
                    objects[object].work[5]--;
                    slPopMatrix();
                }
            }
        } else {
            if (objects[object].work[5] && !(objects[object].age & 1)) {
                slPushUnitMatrix();
                slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                rotate_matrix(objects[object].turn_order, &objects[object].angle);
                if (objects[object].work[5] & 1) {
                    slCalcPoint(0, -0x80000, 0x400000, &place);
                    get_angles_to_player(&objects[object].position, angles);
                    if (strength < 0x8000)
                        i = 3;
                    else
                        i = 5;
                    new_shots_fan(0, &place, 0x8018, angles[0], angles[1], i);
                } else {
                    slCalcPoint(0, -0x80000, -0x400000, &place);
                    get_angles_to_player(&objects[object].position, angles);
                    if (strength < 0x8000)
                        i = 3;
                    else
                        i = 5;
                    new_shots_fan(0, &place, 0x8018, angles[0], angles[1], i);
                }
                slPopMatrix();
                objects[object].work[5]--;
            }
        }
        if (!objects[object].work[4]) {
            get_angles_to_player(&objects[object].position, angles);
            if (objects[object].angle.y != angles[0]) {
                if ((u16)(objects[object].angle.y - angles[0]) < 0x8000) {
                    part = (u16)(objects[object].angle.y - angles[0]) >> 3;
                    if (part < 512)
                        part = 512;
                    objects[object].angle.y -= part;
                    if ((u16)(objects[object].angle.y - angles[0]) > 0x8000)
                        objects[object].angle.y = angles[0];
                } else {
                    part = (u32)(-(u16)(objects[object].angle.y - angles[0]) & 0x7FFF) >> 3;
                    if (part < 512)
                        part = 512;
                    objects[object].angle.y += part;
                    if ((u16)(objects[object].angle.y - angles[0]) < 0x8000)
                        objects[object].angle.y = angles[0];
                }
            }
        }
        objects[object].work[28] += 2048;
        objects[object].work[29] = slSin(objects[object].work[28]) >> 14;
        objects[object].work[26] += 1024;
        objects[object].position.y = (objects[object].work[27] + (slSin(objects[object].work[26]) >> 11)) << 16;
    }
    gauge.column = 10;
    gauge.row = 2;
    gauge.length = 19;
    if (!objects[object].work[8]) {
        gauge.color = 1;
        gauge.amount = slDivFX(0x8000000, objects[object].life << 16);
    } else {
        gauge.color = 0;
        gauge.amount = slDivFX(0x10000000, objects[object].life << 16);
    }
    draw_gauge(gauge);
    if (objects[object].work[8] && !object_destroyed[255] && objects[object].life < 512) {
        say_line(3, 1);
        object_destroyed[255] = 1;
    }
    if (!objects[object].life && objects[object].step >= 0) {
        if (!objects[object].work[8]) {
            objects[object].step = -1;
            objects[object].work[8] = 1;
            objects[object].life = 0x1000;
            objects[object].points = 10000;
            objects[object].work[1] = 128;
            say_line(4, 0);
        } else {
            objects[object].step = -2;
            objects[object].work[1] = 128;
            new_object(6, &place, 1, 1);
            music_fade_out(96);
        }
        objects[object].work[0] = 0;
        free_objects_from_kind(65);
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
    if (objects[object].work[31]) {
        objects[object].work[30] = 0;
        objects[object].work[31] = 0;
    }
    switch (objects[object].work[20]) {
    case 1:
        if (objects[object].work[21] < 16)
            objects[object].work[21]++;
        break;
    case 2:
        if (--objects[object].work[21] < 0) {
            objects[object].work[20] = 0;
            objects[object].work[21] = 0;
        }
        break;
    }
    part = object;
    object = objects[object].after;
    objects[object].offset.y = objects[part].work[29] << 16;
    object = objects[object].after;
    objects[object].offset.y = objects[part].work[29] << 16;
    object = objects[object].after;
    for (i = 0; i < 2; i++) {
        if (!objects[object].hidden && objects[part].work[30])
            objects[object].hidden = ~objects[object].hidden;
        if (objects[object].hidden && !objects[part].work[30])
            objects[object].hidden = 0;
        object = objects[object].after;
    }
    object = objects[object].after;
    object = objects[object].after;
    switch (objects[part].work[24]) {
    case 0:
        for (i = 0; i < 10; i++) {
            objects[object].angle.y = objects[part].angle.y + 0x8000;
            objects[object].angle.z = objects[part].angle.z;
            object = objects[object].after;
        }
        break;
    case 1:
        first = object;
        for (row = 0; row < 2; row++) {
            for (i = 0; i < 5; i++) {
                if (objects[object].hidden)
                    objects[object].hidden = 0;
                objects[object].position.y = slMulFX(-0x280000, objects[part].work[25] << 11);
                objects[object].middle.y = slMulFX(0x140000, objects[part].work[25] << 11) >> 16;
                objects[object].scale.y = objects[part].work[25] << 11;
                object = objects[object].after;
            }
        }
        objects[part].work[25]++;
        if (objects[part].work[25] == 32)
            objects[part].work[24]++;
        object = first;
    case 2:
        for (row = 0; row < 2; row++) {
            for (i = 0; i < 5; i++) {
                get_angles_to_player(&objects[object].matrix.place, angles);
                objects[object].angle.y = turn_angle(objects[object].angle.y, angles[0] + objects[object].work[2], 512);
                objects[object].angle.z = turn_angle(objects[object].angle.z, angles[1] + objects[object].work[3], 512);
                if (!objects[object].work[4]) {
                    objects[object].work[2] = (slMulFX(0x40000000, slRandom()) >> 16) - 0x2000;
                    objects[object].work[3] = (slMulFX(0x40000000, slRandom()) >> 16) - 0x2000;
                    objects[object].work[4] = (slRandom() & 7) + 8;
                } else
                    objects[object].work[4]--;
                object = objects[object].after;
            }
        }
        break;
    case 3:
        for (row = 0; row < 2; row++) {
            if (!row) {
                place.x = objects[part].work[12] << 16;
                place.y = objects[part].work[13] << 16;
                place.z = objects[part].work[14] << 16;
            } else {
                place.x = objects[part].work[15] << 16;
                place.y = objects[part].work[16] << 16;
                place.z = objects[part].work[17] << 16;
            }
            for (i = 0; i < 5; i++) {
                if (objects[part].work[11] >= 0 && objects[part].work[11] % 5 == i)
                    objects[object].hit |= 1;
                angles_between(&objects[object].matrix.place, &place, angles);
                objects[object].angle.y = turn_angle(objects[object].angle.y, angles[0], 512);
                objects[object].angle.z = turn_angle(objects[object].angle.z, angles[1], 512);
                object = objects[object].after;
            }
        }
        break;
    }
    for (i = 0; i < 2; i++) {
        if (objects[part].work[20])
            objects[object].angle.z = -objects[part].work[21] * 1024;
        object = objects[object].after;
    }
    for (i = 0; i < 2; i++) {
        switch (objects[part].work[22]) {
        case 1:
            if (!i)
                objects[object].angle.y = turn_angle(objects[object].angle.y, 0xAAA, 512);
            else
                objects[object].angle.y = turn_angle(objects[object].angle.y, 0x7556, 512);
            object = objects[object].after;
            objects[object].angle.x = turn_angle(objects[object].angle.x, 0xC000, 512);
            object = objects[object].after;
            object = objects[object].after;
            break;
        case 2:
            object = objects[object].after;
            object = objects[object].after;
            if (objects[object].hidden)
                objects[object].hidden = 0;
            objects[object].frame ^= 8;
            object = objects[object].after;
            break;
        }
    }
}


