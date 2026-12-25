/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void slTranslate(), slGetTranslate(), slLoadMatrix(), slLoadTranslate(), slRotY(), slUnitAngle();
extern s32 stop_stage_fades(), slow_down_x(), slow_down_z(), angles_between(), angles_to_vector(), clear_gauge(), clear_shots(), distance(), distance_to_player(), draw_gauge(), free_object_parts(), free_objects_from_kind(), get_angles_to_player(), music_play_after(), new_object(), new_shot(), rotate_matrix(), say_line(), section_load_later(), slCalcPoint(), slDivFX(), slMulFX(), slPopMatrix(), slPushMatrix(), slPushUnitMatrix(), slRandom(), slSin(), sound_change_map_end(), sound_change_map_start(), start_color_fade(), start_color_offset_fade(), turn_angle(), turn_angle_smooth();
extern Camera cameras[4];
extern Object objects[112];
extern Player player;
extern Target targets[16];
extern u16 camera_wanted;
extern s16 debug_on;
extern s16 no_disc;
extern s16 stage_over;
extern s8 object_destroyed[];
extern s16 second_battle;
extern s16 section_loading;
extern s16 sound_map_change[];
extern u16 strength;
void obj_boss_stage_2(s8 object)
{
    Vector place, tail;
    ANGLE angles[2];
    Vector step;
    FIXED colors[3][3] = { { -255, -255, -255 }, { 0, 0, 0 }, { 255, 255, 255 } };
    s16 parts[16][18] = {
        { 0, 100, 0, 0, 0, 7, 0, 0, -8192, 0, 0, 0, 0, 128, 0, 4096, 10000, 0 },
        { 0, 101, 104, -84, 0, 3, 0, 0, 0, -176, 72, 0, 2, 192, 32, -1, 100, 0 },
        { 0, 104, 0, 0, 40, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 104, 0, 0, -40, 2, 0, -32768, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 2, 105, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1 },
        { 2, 106, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1 },
        { 3, 105, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1 },
        { 3, 106, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1 },
        { 0, 102, 0, 136, 0, 7, 0, 0, 0, 0, -44, 0, 0, 40, 0, -1, 0, 1 },
        { 8, 102, 0, 80, 0, 7, 0, 0, 0, 0, -44, 0, 0, 40, 0, -1, 0, 1 },
        { 9, 102, 0, 80, 0, 7, 0, 0, 0, 0, -44, 0, 0, 40, 0, -1, 0, 1 },
        { 10, 102, 0, 80, 0, 7, 0, 0, 0, 0, -44, 0, 0, 40, 0, -1, 0, 1 },
        { 11, 102, 0, 80, 0, 7, 0, 0, 0, 0, -44, 0, 0, 40, 0, -1, 0, 1 },
        { 12, 102, 0, 80, 0, 7, 0, 0, 0, 0, -44, 0, 0, 40, 0, -1, 0, 1 },
        { 13, 102, 0, 80, 0, 7, 0, 0, 0, 0, -44, 0, 0, 40, 0, -1, 0, 1 },
        { 14, 103, 0, 112, 0, 7, 0, 0, 0, 0, -76, 0, 0, 40, 0, -1, 0, 1 }
    };
    s16 steps[8] = { 0, 0, 1, 2, 1, 0, 2, 1 };
    Gauge gauge;
    s16 part, i, count;
    s32 value;
    s16 wait1, wait2, wait3, wait4, wait5;

    if (objects[object].flags > 0) {
        if (!no_disc) {
            if (!objects[object].work[0]) {
                second_battle = 1;
                if (section_load_later(7))
                    return;
                objects[object].work[0] = 1;
                return;
            }
            if (section_loading)
                return;
            if (sound_map_change[0] < 0)
                return;
            switch (objects[object].work[0]) {
            case 1:
                sound_change_map_start(8, 0);
                objects[object].work[0]++;
                return;
            case 2:
                if (section_load_later(8))
                    return;
                objects[object].work[0]++;
                return;
            case 3:
                sound_change_map_end();
                music_play_after(0);
                break;
            }
        }
        stop_stage_fades();
        start_color_fade(1, 0xD00, 0x1400, 0x100, 0, 0);
        objects[object].flags |= 0x8360;
        i = 0;
        for (part = object; part >= 0; part = objects[part].after) {
            objects[part].flags |= 64;
            objects[part].shape = parts[i][12];
            objects[part].radius = parts[i][13];
            objects[part].height = parts[i][14];
            objects[part].middle.x = parts[i][9];
            objects[part].middle.y = parts[i][10];
            objects[part].middle.z = parts[i][11];
            if (i) {
                objects[part].position.x = parts[i][2] << 16;
                objects[part].position.y = parts[i][3] << 16;
                objects[part].position.z = parts[i][4] << 16;
            }
            objects[part].angle.x = parts[i][6];
            objects[part].angle.y = parts[i][7];
            objects[part].angle.z = parts[i][8];
            objects[part].model = parts[i][1];
            objects[part].turn_order = parts[i][5];
            objects[part].parent = parts[i][0];
            objects[part].life = parts[i][15];
            objects[part].points = parts[i][16];
            if (parts[i][17]) {
                if (parts[i][17] < 0)
                    objects[part].flags &= ~64;
                else
                    objects[part].matrix_flags |= 128;
            }
            i++;
        }
        objects[object].work[0] = 0;
        objects[object].work[1] = 64;
        objects[object].work[2] = 0;
        objects[object].work[4] = 16;
        objects[object].work[5] = 0;
        objects[object].work[6] = 256;
        objects[object].work[7] = 32;
        objects[object].work[8] = 0;
        objects[object].work[10] = 0;
        objects[object].work[12] = 0;
        objects[object].work[19] = 0;
        objects[object].work[20] = 0;
        objects[object].work[21] = 0;
        objects[object].work[22] = 0;
        objects[object].work[23] = 0;
        objects[object].work[25] = 0;
        objects[object].work[26] = 0x2000;
        objects[object].work[27] = 0;
        objects[object].work[28] = -1;
        objects[object].work[29] = 1024;
        objects[object].work[30] = 0;
        objects[object].work[31] = 0;
        objects[object].unknown_7A = 64;
        objects[object].position.y = 0;
        camera_wanted = 2;
        cameras[2].position.x = objects[object].position.x;
        cameras[2].position.y = objects[object].position.y;
        cameras[2].position.z = objects[object].position.z;
        cameras[2].yaw = objects[object].angle.y - 0x2000;
        cameras[2].roll = -0x2000;
        cameras[2].distance = 0x2000000;
        cameras[2].height = 0;
        objects[object].speed.y = -0x200000;
        start_color_fade(4, 0xD2E, 0x142E, 1, 0, 12);
        start_color_fade(4, 0xD3E, 0x143E, 1, 0, 8);
        start_color_fade(4, 0xD4E, 0x144E, 1, 0, 12);
        start_color_fade(4, 0xD6E, 0x146E, 1, 0, 8);
        start_color_fade(4, 0xD7E, 0x147E, 1, 0, 12);
        start_color_fade(5, 0x1451, 0x1451, 8, 0, -8);
        for (part = 0; part <= 15; part++)
            targets[part].on = 0;
        object_destroyed[255] = 0;
        targets[0].on = -1;
        object_destroyed[0] = targets[0].number = 0;
    }
    switch (objects[object].step) {
    case 0:
        switch (objects[object].work[0]) {
        case 0:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 64;
                cameras[2].distance = 0x2000000;
                cameras[2].roll = -0x2000;
                objects[object].speed.y = 0;
            } else
                cameras[2].distance = -objects[object].position.y + 0x2000000;
            if (objects[object].speed.y < 0)
                objects[object].speed.y += 0xC000;
            if (cameras[2].roll < 0x2000)
                cameras[2].roll += 512;
            if (objects[object].work[27] < 64)
                objects[object].work[27] += 2;
            break;
        case 1:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 64;
                cameras[2].distance = 0x4000000;
                cameras[2].yaw = objects[object].angle.y - 0x8000;
                cameras[2].roll = 0x2000;
            }
            cameras[2].yaw += 512;
            break;
        default:
            if (!--objects[object].work[1]) {
                objects[object].step++;
                camera_wanted = 0;
                for (part = object; part >= 0; part = objects[part].after) {
                    if (objects[part].life)
                        objects[part].hit_by |= 0x8080;
                }
            }
            cameras[2].distance -= 0x80000;
            break;
        }
        cameras[2].position.x = objects[object].position.x;
        cameras[2].position.y = objects[object].position.y;
        cameras[2].position.z = objects[object].position.z;
        break;
    case 1:
        if (objects[object].work[7]) {
            angles[0] = player.yaw - 0x4000;
            slPushUnitMatrix();
            slTranslate(player.position.x, player.position.y, player.position.z);
            slRotY(angles[0]);
            slCalcPoint(slMulFX(0x4000000, slSin((s16)(objects[object].work[5] * 2))) + 0x3000000, 0, slMulFX(0x4000000, slSin(objects[object].work[5])), &place);
            slPopMatrix();
            value = distance(&objects[object].position, &place) >> 5;
            angles_between(&objects[object].position, &place, angles);
            angles_to_vector(angles[0], 0, value, &objects[object].speed);
            objects[object].angle.y = turn_angle_smooth(objects[object].angle.y, angles[0]);
            objects[object].work[7]--;
        } else
            objects[object].work[7] = (slRandom() & 7) + 8;
        objects[object].work[5] += objects[object].work[6];
        if (!objects[object].work[5] && slRandom() < 0x2000)
            objects[object].work[6] = -objects[object].work[6];
        objects[object].angle.z = turn_angle_smooth(objects[object].angle.z, -0x2000);
        if (objects[object].work[11]) {
            if (!--objects[object].work[11])
                objects[object].work[10] = 3;
        } else
            objects[object].work[11] = 64;
        if (objects[object].work[10] && !(objects[object].age & 7) && strength >= 0x4000) {
            part = object;
            for (i = 0; i <= 7; i++)
                part = objects[part].after;
            if (strength < 0x8000) {
                for (i = 0; i <= 7; i++) {
                    new_shot(3, &objects[part].matrix.place, 0x8018, objects[object].angle.y + 0x4000, 0);
                    new_shot(3, &objects[part].matrix.place, 0x8018, objects[object].angle.y - 0x4000, 0);
                    part = objects[part].after;
                }
            } else {
                for (i = 0; i <= 7; i++) {
                    new_shot(0, &objects[part].matrix.place, 24, 0, 0);
                    part = objects[part].after;
                }
            }
        }
        if (!--objects[object].unknown_7A) {
            if (distance_to_player(&objects[object].position) < 0x4000000) {
                objects[object].work[0] = 0;
                objects[object].work[8] = objects[object].position.y >> 16;
                objects[object].step = steps[objects[object].work[2]] + 2;
                objects[object].work[2] = objects[object].work[2] + 1 & 7;
            }
            objects[object].unknown_7A = (slRandom() & 31) + 32;
        }
        break;
    case 2:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            objects[object].work[1] = 32;
            objects[object].work[20] = 1;
            objects[object].work[23] = -0x2000;
            break;
        case 1:
            if (objects[object].speed.y > -0x80000)
                objects[object].speed.y -= 0x8000;
            wait1 = objects[object].work[1]--;
            if (!wait1) {
                objects[object].work[0]++;
                objects[object].work[1] = 16;
                objects[object].work[20] = 0;
            }
            if (objects[object].work[4] > 0)
                objects[object].work[4]--;
            break;
        case 2:
            if (objects[object].speed.y < 0)
                objects[object].speed.y += 0x8000;
            get_angles_to_player(&objects[object].position, angles);
            objects[object].angle.y = turn_angle_smooth(objects[object].angle.y, angles[0]);
            objects[object].angle.z = turn_angle_smooth(objects[object].angle.z, angles[1]);
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 90;
                objects[object].work[9] = 8;
            }
            break;
        case 3:
            if (objects[object].work[29] < 0x2000)
                objects[object].work[29] += 256;
            if (objects[object].work[9] && !(objects[object].age & 3)) {
                slPushUnitMatrix();
                slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                rotate_matrix(objects[object].turn_order, &objects[object].angle);
                slPushMatrix();
                slTranslate(0, slRandom() * 256 - 0x800000, slRandom() * 128 + 0x400000);
                slGetTranslate(&place);
                part = new_object(74, &place, 0, 1);
                if (part >= 0) {
                    objects[part].angle.y = objects[object].angle.y;
                    objects[part].angle.z = objects[object].angle.z;
                }
                slPopMatrix();
                slTranslate(0, slRandom() * 256 - 0x800000, slRandom() * 128 - 0xC00000);
                slGetTranslate(&place);
                part = new_object(74, &place, 0, 1);
                if (part >= 0) {
                    objects[part].angle.y = objects[object].angle.y;
                    objects[part].angle.z = objects[object].angle.z;
                }
                slPopMatrix();
                objects[object].work[9]--;
            }
            wait2 = objects[object].work[1]--;
            if (!wait2) {
                objects[object].work[0]++;
                objects[object].work[1] = 16;
            }
            break;
        default:
            if (objects[object].work[4] < 16)
                objects[object].work[4]++;
            if (objects[object].work[29] > 1024)
                objects[object].work[29] -= 256;
            if (objects[object].speed.y < 0x80000)
                objects[object].speed.y += 0x8000;
            if (objects[object].position.y >> 16 >= objects[object].work[8]) {
                objects[object].position.y = objects[object].work[8] << 16;
                objects[object].speed.y = 0;
                objects[object].step = 1;
                objects[object].work[20] = 0;
            }
            break;
        }
        angles_to_vector(objects[object].angle.y, 0, objects[object].work[4] << 15, &step);
        objects[object].speed.x = step.x;
        objects[object].speed.z = step.z;
        break;
    case 3:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            objects[object].work[1] = 16;
            break;
        case 1:
            slow_down_x(object, 0x8000);
            slow_down_z(object, 0x8000);
            get_angles_to_player(&objects[object].position, angles);
            objects[object].angle.y = turn_angle_smooth(objects[object].angle.y, angles[0] + 0x8000);
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 64;
                objects[object].work[9] = 0;
            }
            break;
        case 2:
            angles_to_vector(objects[object].angle.y, objects[object].work[9] + 0x4000, 0x200000, &objects[object].speed);
            objects[object].angle.z += 1024;
            objects[object].work[9] += 512;
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 16;
                objects[object].speed.x = objects[object].speed.y = objects[object].speed.z = 0;
            }
            break;
        case 3:
            get_angles_to_player(&objects[object].position, angles);
            objects[object].angle.z = turn_angle_smooth(objects[object].angle.z, angles[1]);
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 64;
                objects[object].work[9] = 8;
            }
            break;
        case 4:
            if (objects[object].work[9] && !(objects[object].age & 1)) {
                place.x = objects[object].position.x;
                place.y = objects[object].position.y + 0x500000;
                place.z = objects[object].position.z;
                new_shot(24, &place, 24, objects[object].angle.y + (slRandom() & 0x1FFF) - 0x1000, objects[object].angle.z + (slRandom() & 0x1FFF) - 0x1000);
                objects[object].work[9]--;
            }
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 16;
            }
            break;
        default:
            if (objects[object].speed.y < 0x80000)
                objects[object].speed.y += 0x8000;
            objects[object].position.y += objects[object].speed.y;
            if (objects[object].position.y >> 16 >= objects[object].work[8]) {
                objects[object].position.y = objects[object].work[8] << 16;
                objects[object].speed.y = 0;
                objects[object].step = 1;
            }
            break;
        }
        break;
    case 4:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            objects[object].work[1] = 32;
            break;
        case 1:
            slow_down_x(object, 0x8000);
            slow_down_z(object, 0x8000);
            if (objects[object].speed.y > -0x80000)
                objects[object].speed.y -= 0x8000;
            wait3 = objects[object].work[1]--;
            if (!wait3) {
                objects[object].work[0]++;
                objects[object].work[1] = 32;
                objects[object].work[3] = 0;
            }
            break;
        case 2:
            if (objects[object].speed.y < 0)
                objects[object].speed.y += 0x8000;
            get_angles_to_player(&objects[object].position, angles);
            objects[object].angle.y = turn_angle(objects[object].angle.y, angles[0], 1024);
            if (objects[object].work[26] > 0)
                objects[object].work[26] -= 256;
            wait4 = objects[object].work[1]--;
            if (!wait4) {
                objects[object].work[0]++;
                objects[object].work[1] = 120;
                objects[object].work[9] = objects[object].angle.y;
                part = new_object(76, &objects[object].position, 0, 0);
                if (part >= 0)
                    objects[object].work[28] = part;
                angles_to_vector(objects[object].angle.y, 0, 0x100000, &objects[object].speed);
            }
            break;
        case 3:
            objects[object].angle.y = turn_angle_smooth(objects[object].angle.y, objects[object].work[9] + (slMulFX(0x20000000, slSin(objects[object].work[3])) >> 16));
            objects[object].work[3] += 1024;
            part = objects[object].work[28];
            if (part >= 0) {
                slPushUnitMatrix();
                slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                rotate_matrix(objects[object].turn_order, &objects[object].angle);
                slTranslate(0x1400000, -0x500000, 0);
                slGetTranslate(&place);
                slPopMatrix();
                objects[part].position.x = place.x;
                objects[part].position.y = place.y;
                objects[part].position.z = place.z;
                objects[part].angle.y = objects[object].angle.y;
            }
            wait5 = objects[object].work[1]--;
            if (!wait5) {
                objects[object].work[0]++;
                objects[object].work[1] = 16;
                if (part >= 0) {
                    free_object_parts(part);
                    objects[object].work[28] = -1;
                }
            }
            break;
        default:
            if (objects[object].work[26] < 0x2000)
                objects[object].work[26] += 512;
            slow_down_x(object, 0x8000);
            slow_down_z(object, 0x8000);
            if (objects[object].speed.y < 0x80000)
                objects[object].speed.y += 0x8000;
            if (objects[object].position.y >> 16 >= objects[object].work[8]) {
                objects[object].position.y = objects[object].work[8] << 16;
                objects[object].speed.y = 0;
                objects[object].step = 1;
            }
            break;
        }
        break;
    case -1:
        place.x = objects[object].position.x + slRandom() * 128 - 0x400000;
        place.y = slRandom() * 128 + objects[object].position.y - 0x400000;
        place.z = slRandom() * 128 + objects[object].position.z - 0x400000;
        new_object(15, &place, 0x3000, 1);
        if (objects[object].speed.y < 0x20000)
            objects[object].speed.y += 0x4000;
        if (objects[object].work[0] && objects[object].work[27])
            objects[object].work[27]--;
        switch (objects[object].work[0]) {
        case 0:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 5;
            }
            break;
        case 1:
            if (objects[object].work[1] && objects[object].age & 3) {
                place.x = slRandom() * 128 + objects[object].position.x - 0x400000;
                place.y = slRandom() * 128 + objects[object].position.y - 0x400000;
                place.z = slRandom() * 128 + objects[object].position.z - 0x400000;
                new_object(15, &place, 0, 1);
                objects[object].work[1]--;
                if (!objects[object].work[1]) {
                    objects[object].work[0]++;
                    objects[object].work[1] = 64;
                    objects[object].work[2] = 13;
                    part = objects[object].after;
                    objects[part].life = 0;
                }
            }
            break;
        case 2:
            if (objects[object].work[31] != -0x3000) {
                objects[object].work[31] += objects[object].work[30];
                if (objects[object].work[31] < -0x3000)
                    objects[object].work[31] = -0x3000;
                if (objects[object].work[30] < -256)
                    objects[object].work[30] += 64;
            }
            if (objects[object].work[2] > 7 && !(objects[object].age & 7)) {
                part = object;
                for (i = 0; i < objects[object].work[2]; i++)
                    part = objects[part].after;
                objects[part].life = 0;
                objects[object].work[2]--;
            }
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 128;
                start_color_offset_fade(0, 16, 8, colors[1], colors[2]);
                start_color_offset_fade(1, 64, 8, colors[1], colors[0]);
            }
            break;
        default:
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
            if (!--objects[object].work[1]) {
                gauge.column = 10;
                gauge.row = 2;
                gauge.length = 19;
                clear_gauge(gauge);
                free_object_parts(object);
                start_color_offset_fade(0, 16, 8, colors[2], colors[1]);
                start_color_offset_fade(1, 64, 8, colors[0], colors[1]);
                if (!debug_on)
                    stage_over = 1;
                camera_wanted = 0;
                return;
            }
            break;
        }
        if (objects[object].work[0])
            objects[object].position.y += objects[object].speed.y;
        cameras[2].yaw -= 128;
        cameras[2].distance = objects[object].position.y + 0x5000000;
        cameras[2].position.x = objects[object].position.x;
        cameras[2].position.y = objects[object].position.y;
        cameras[2].position.z = objects[object].position.z;
        break;
    }
    if (objects[object].step >= 0) {
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        targets[0].x = objects[object].position.x;
        targets[0].unknown_08 = objects[object].position.y;
        targets[0].z = objects[object].position.z;
        slPushUnitMatrix();
        slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
        rotate_matrix(objects[object].turn_order, &objects[object].angle);
        slPushMatrix();
        slTranslate(0, slMulFX(slRandom(), 0x800000) + 0x400000, slMulFX(slRandom(), 0x1000000) + 0x280000);
        slGetTranslate(&place);
        new_object(72, &place, 0, 1);
        slPopMatrix();
        slTranslate(0, slMulFX(slRandom(), 0x800000) + 0x400000, -0x280000 - slMulFX(slRandom(), 0x1000000));
        slGetTranslate(&place);
        new_object(72, &place, 0, 1);
        slPopMatrix();
        objects[object].work[31] = slSin(objects[object].work[30]) >> 3;
        objects[object].work[30] += objects[object].work[29];
        if (!objects[object].work[20]) {
            objects[object].work[22] = slSin(objects[object].work[21]) >> 3;
            objects[object].work[21] += 512;
        } else if (objects[object].work[22] - objects[object].work[23] != 0) {
            if ((u16)(objects[object].work[22] - objects[object].work[23]) < 0x8000) {
                objects[object].work[22] -= 512;
                if ((u16)(objects[object].work[22] - objects[object].work[23]) > 0x8000)
                    objects[object].work[22] = objects[object].work[23];
            } else {
                objects[object].work[22] += 512;
                if ((u16)(objects[object].work[22] - objects[object].work[23]) < 0x8000)
                    objects[object].work[22] = objects[object].work[23];
            }
        }
        gauge.column = 10;
        gauge.row = 2;
        gauge.length = 19;
        gauge.color = 0;
        gauge.amount = slDivFX(0x10000000, objects[object].life << 16);
        draw_gauge(gauge);
        if (!object_destroyed[255] && objects[object].life < 512) {
            say_line(3, 1);
            object_destroyed[255] = 1;
        }
        if (!objects[object].life) {
            part = objects[object].work[28];
            if (part >= 0)
                free_object_parts(part);
            objects[object].speed.x = 0;
            objects[object].speed.y = 0;
            objects[object].speed.z = 0;
            objects[object].step = -1;
            objects[object].work[0] = 0;
            objects[object].work[1] = 128;
            objects[object].work[30] = -1024;
            for (part = object; part >= 0; part = objects[part].after)
                objects[part].hit_by &= 0x7F7F;
            if (objects[object].work[16] >= 0) {
                part = objects[object].work[16];
                objects[part].life = 0;
            }
            clear_shots();
            free_objects_from_kind(66);
            camera_wanted = 2;
            cameras[2].position.x = objects[object].position.x;
            cameras[2].position.y = objects[object].position.y;
            cameras[2].position.z = objects[object].position.z;
            cameras[2].distance = 0x2000000;
            cameras[2].distance = objects[object].position.y + 0x6000000;
            cameras[2].height = 0;
            cameras[3].position.x = 0;
            cameras[2].yaw = -0x1000;
            cameras[2].yaw = slRandom();
            cameras[2].roll = 512;
            new_object(7, &objects[object].position, object, 1);
            targets[0].on = 0;
        }
    }
    part = object;
    object = objects[object].after;
    if (!objects[object].step)
        objects[object].angle.z = objects[part].work[26];
    object = objects[object].after;
    objects[object].angle.y = objects[part].work[31];
    objects[object].scale.y = objects[part].work[27] << 10;
    objects[object].scale.z = objects[part].work[27] << 10;
    object = objects[object].after;
    objects[object].angle.y = -0x8000 - objects[part].work[31];
    objects[object].scale.y = objects[part].work[27] << 10;
    objects[object].scale.z = objects[part].work[27] << 10;
    object = objects[object].after;
    objects[object].scale.y = objects[part].work[27] << 10;
    objects[object].scale.z = objects[part].work[27] << 10;
    object = objects[object].after;
    objects[object].scale.y = objects[part].work[27] << 10;
    objects[object].scale.z = objects[part].work[27] << 10;
    object = objects[object].after;
    objects[object].scale.y = objects[part].work[27] << 10;
    objects[object].scale.z = objects[part].work[27] << 10;
    object = objects[object].after;
    objects[object].scale.y = objects[part].work[27] << 10;
    objects[object].scale.z = objects[part].work[27] << 10;
    object = objects[object].after;
    if (objects[part].step) {
        count = 0;
        slPushUnitMatrix();
        slLoadTranslate(objects[part].position.x, objects[part].position.y, objects[part].position.z);
        rotate_matrix(objects[part].turn_order, &objects[part].angle);
        while (object >= 0) {
            slTranslate((objects[object].middle.x << 16) + objects[object].position.x, (objects[object].middle.y << 16) + objects[object].position.y, (objects[object].middle.z << 16) + objects[object].position.z);
            slGetTranslate(&place);
            slPushMatrix();
            slLoadMatrix(&objects[object].matrix);
            slCalcPoint(-(objects[object].middle.x << 16), -(objects[object].middle.y << 16), -(objects[object].middle.z << 16), &tail);
            slPopMatrix();
            tail.y += 0x80000;
            angles_between(&tail, &place, angles);
            if (tail.y > -0x100000) {
                tail.y = -0x100000;
                angles_between(&tail, &place, angles);
            }
            objects[object].angle.y = angles[0];
            objects[object].angle.z = angles[1] - 0x4000;
            slUnitAngle(0);
            rotate_matrix(objects[object].turn_order, &objects[object].angle);
            slTranslate(-(objects[object].middle.x << 16), -(objects[object].middle.y << 16), -(objects[object].middle.z << 16));
            object = objects[object].after;
            count++;
        }
        slPopMatrix();
        objects[part].work[19] = count;
    }
}


