/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void __movstr();
extern s32 __ashrsi3();
extern s32 __ashlsi3();
extern u8 data_06049CD4[];
extern u8 WORK_RAM_LOW[];
typedef struct { s32 x[4]; } Block16;
extern void slTranslate(), boss4_change_shape(), boss4_light_colors(), boss4_make_matrices(), boss4_place_guns(), slGetTranslate(), slLoadTranslate(), slRotY();
extern s32 kill_objects_from_kind(), say_line(), sound_change_map_start(), draw_gauge(), clear_gauge(), angles_to_vector(), boss4_launch(), boss4_part_falls(), boss4_range(), clear_shots(), free_object_parts(), get_angles_to_player(), music_play_after(), new_object(), rotate_matrix(), section_load_later(), shoot_snake_laser(), slCalcPoint(), slDivFX(), slPopMatrix(), slPushMatrix(), slPushUnitMatrix(), slRandom(), slow_down_y(), sound_change_map_end(), start_color_fade(), start_color_offset_fade(), stop_stage_fades(), turn_angle(), turn_angle_smooth();
extern Camera cameras[4];
extern Object objects[112];
extern Player player;
extern Target targets[16];
extern s8 boss4_tentacles_off;
extern u16 camera;
extern s16 data_06021FC4;
extern s16 data_060235DC;
extern s16 data_060235E6;
extern u8 data_0606A640[];
extern s8 object_destroyed[];
extern s16 second_battle;
extern s16 section_loading;
extern s16 sound_map_change[];
void obj_boss_stage_4(s8 object)
{
    Vector place;
    s8 numbers[16];
    ANGLE angles[2];
    Vector step;
    s16 parts[16][14] = {
        { 0, 112, 0, 0, 0, 2, 0, 0, 0, 0, 256, 0, -32768, 0 },
        { 0, 113, 493, 81, 0, 0, 0, 0, 0, 0, 192, 0, -32000, 1500 },
        { 1, 114, 531, -1, 0, 0, 0, 0, 0, 2, 160, 128, -32000, 1500 },
        { 0, 123, -150, -318, 0, 0, 0, 0, 0, 0, 144, 0, -32000, 5000 },
        { 0, 125, -238, 70, -447, 0, 0, 0, 0, 0, 192, 0, -32000, 500 },
        { 0, 124, -238, 70, 447, 0, 0, 0, 0, 0, 192, 0, -32000, 500 },
        { 2, 115, 269, 0, -56, 3, 0, 0, 0, 2, 512, 84, 1024, 500 },
        { 2, 116, 269, 0, 56, 3, 0, 0, 0, 2, 512, 84, 1024, 500 },
        { 1, 117, -49, -55, -283, 1, 0, 0, 0, 0, 128, 0, 0, 0 },
        { 1, 120, -49, -56, 283, 1, 0, 0, 0, 0, 128, 0, 0, 0 },
        { 1, 118, -49, 55, -283, 1, 0, 0, 0, 0, 128, 0, 0, 0 },
        { 1, 119, -49, 54, 283, 1, 0, 0, 0, 0, 128, 0, 0, 0 },
        { 4, 122, 112, -176, 64, 3, 0, 0, 0, 0, 128, 0, 0, 0 },
        { 4, 121, 112, 176, 64, 3, 0, 0, 0, 0, 128, 0, 0, 0 },
        { 5, 126, 112, -176, -64, 3, 0, 0, 0, 0, 128, 0, 0, 0 },
        { 5, 127, 112, 176, -64, 3, 0, 0, 0, 0, 128, 0, 0, 0 }
    };
    FIXED colors[3][3] = { { -255, -255, -255 }, { 0, 0, 0 }, { 255, 255, 255 } };
    FIXED muzzles[6][3] = {
        { 33554432, 2097152, -2097152 },
        { 33554432, 2097152, 2097152 },
        { 37748736, 2097152, -2097152 },
        { 37748736, 2097152, 2097152 },
        { 41943040, 2097152, -2097152 },
        { 41943040, 2097152, 2097152 }
    };
    s16 steps[16] = { 3, 4, 5, 2, 4, 5, 5, 4, 3, 5, 2, 5, 4, 3, 4, 2 };
    Gauge gauge;
    s32 i, part, height, value;

    if (objects[object].flags > 0) {
        if (!data_060235DC) {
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
        for (part = 0; part <= 28; part++)
            data_0606A640[part] = 0;
        second_battle = 1;
        objects[object].flags |= 0x8300;
        i = 0;
        for (part = object; part >= 0; part = objects[part].after, i++) {
            objects[part].flags |= 64;
            objects[part].shape = parts[i][9];
            objects[part].radius = parts[i][10] >> 1;
            objects[part].height = parts[i][11] >> 1;
            objects[part].middle.x = parts[i][6] >> 1;
            objects[part].middle.y = parts[i][7] >> 1;
            objects[part].middle.z = parts[i][8] >> 1;
            if (i) {
                objects[part].position.x = parts[i][2] << 15;
                objects[part].position.y = parts[i][3] << 15;
                objects[part].position.z = parts[i][4] << 15;
            }
            objects[part].model = parts[i][1];
            objects[part].frame = 48;
            objects[part].turn_order = parts[i][5];
            objects[part].parent = parts[i][0];
            if (i)
                objects[part].work[31] = numbers[objects[part].parent];
            objects[part].life = parts[i][12];
            objects[part].points = parts[i][13];
            objects[part].damage = 128;
            numbers[i] = part;
        }
        objects[object].work[0] = 0;
        objects[object].work[1] = 64;
        objects[object].work[4] = 24;
        objects[object].work[5] = 0;
        objects[object].work[6] = 128;
        objects[object].work[8] = 0;
        objects[object].work[9] = 64;
        objects[object].work[16] = 0;
        objects[object].work[18] = 0;
        objects[object].work[19] = 0;
        objects[object].work[20] = 0;
        objects[object].work[27] = -1;
        object_destroyed[0] = 0;
        angles[0] = player.yaw + (s16)((slRandom() & 0x1FFF) - 0x5000);
        slPushUnitMatrix();
        slTranslate(player.position.x, player.position.y, player.position.z);
        slRotY(angles[0]);
        slTranslate(0x22000000, 0, 0);
        slGetTranslate(&objects[object].position);
        slPopMatrix();
        if (objects[object].position.y > -0x2000000)
            objects[object].position.y = -0x2000000;
        if (objects[object].position.y < -0x6000000)
            objects[object].position.y = -0x6000000;
        objects[object].angle.y = objects[object].work[5] = -(ANGLE)(angles[0] + 0x8000);
        camera = 2;
        cameras[2].position.x = objects[object].position.x;
        cameras[2].position.y = objects[object].position.y;
        cameras[2].position.z = objects[object].position.z;
        cameras[2].yaw = objects[object].angle.y - 0x8000;
        cameras[2].roll = 0;
        cameras[2].distance = 0x9000000;
        cameras[2].height = 0;
        start_color_fade(4, 0xD02, 0x1402, 2, 0, 6);
        start_color_fade(4, 0xD1D, 0x141D, 2, 0, 4);
        start_color_fade(4, 0xD2D, 0x142D, 2, 0, 4);
        start_color_fade(4, 0xD52, 0x1452, 2, 0, 6);
        start_color_fade(4, 0xD8D, 0x148E, 2, 0, 4);
        for (part = 0; part <= 15; part++)
            targets[part].on = 0;
        targets[0].on = -1;
        targets[0].number = 2;
        object_destroyed[2] = 0;
        object_destroyed[255] = 0;
        return;
    }
    switch (objects[object].step) {
    case 0:
        boss4_light_colors(objects[object].work[1] & 31);
        switch (objects[object].work[0]) {
        case 0:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 96;
                slPushUnitMatrix();
                slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                rotate_matrix(objects[object].turn_order, &objects[object].angle);
                slCalcPoint(0x8000000, 0, 0, &place);
                slPopMatrix();
                cameras[2].position.x = place.x;
                cameras[2].position.y = place.y;
                cameras[2].position.z = place.z;
                cameras[2].yaw = objects[object].angle.y - 0x6000;
                cameras[2].roll = -0x1000;
                cameras[2].distance = 0x4000000;
            }
            break;
        case 1:
            if (objects[object].work[1] > 65) {
                for (part = object; part >= 0; part = objects[part].after)
                    objects[part].frame ^= 48;
            }
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 96;
                cameras[2].position.x = objects[object].position.x;
                cameras[2].position.y = objects[object].position.y;
                cameras[2].position.z = objects[object].position.z;
                cameras[2].yaw = objects[object].angle.y + 0x7E00;
                cameras[2].roll = 768;
                cameras[2].distance = 0x8000000;
            } else
                cameras[2].yaw += 128;
            break;
        case 2:
            if (!--objects[object].work[1]) {
                for (part = object; part >= 0; part = objects[part].after) {
                    objects[part].frame = 0;
                    if (objects[part].life)
                        objects[part].hit_by |= 0x8880;
                }
                objects[object].step++;
                camera = 0;
            }
            break;
        }
        break;
    case 1:
        objects[object].work[9]--;
        if (!objects[object].work[9]) {
            objects[object].work[0] = 0;
            part = 0;
            switch (steps[objects[object].work[8]]) {
            case 2:
                if (objects[object].work[16] & 2)
                    part++;
                break;
            case 3:
                if ((objects[object].work[16] & 48) == 48)
                    part++;
                break;
            case 4:
                if ((objects[object].work[16] & 192) == 192)
                    part++;
                break;
            case 5:
                if (objects[object].work[16] & 2)
                    part++;
                break;
            }
            if (!part) {
                objects[object].step = steps[objects[object].work[8]];
                objects[object].work[9] = 64;
            } else
                objects[object].work[9] = 1;
            objects[object].work[8] = objects[object].work[8] + 1 & 15;
        }
        break;
    case 2:
        if (objects[object].work[16] & 2) {
            objects[object].step = 1;
            break;
        }
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[25] += 2;
            if (objects[object].work[25] == 32) {
                objects[object].work[0]++;
                objects[object].work[1] = 16;
                objects[object].work[2] = 1;
            }
            break;
        case 1:
            if (objects[object].work[2] && !(objects[object].age & 15)) {
                slPushUnitMatrix();
                slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                rotate_matrix(objects[object].turn_order, &objects[object].angle);
                slPushMatrix();
                slTranslate(0xC00000, 0x550000, -0x800000);
                slGetTranslate(&place);
                boss4_launch(object, 77, &place, 0, 1);
                slTranslate(0x400000, 0, 0);
                slGetTranslate(&place);
                boss4_launch(object, 77, &place, 0, 1);
                slPopMatrix();
                slTranslate(0xC00000, 0x550000, 0x800000);
                slGetTranslate(&place);
                boss4_launch(object, 77, &place, 0, 1);
                slTranslate(0x400000, 0, 0);
                slGetTranslate(&place);
                boss4_launch(object, 77, &place, 0xFFFF, 1);
                slPopMatrix();
                objects[object].work[2]--;
            }
            objects[object].work[1]--;
            if (!objects[object].work[1])
                objects[object].work[0]++;
            break;
        case 2:
            objects[object].work[25] -= 2;
            if (!objects[object].work[25])
                objects[object].step = 1;
            break;
        }
        break;
    case 3:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[26]++;
            if (objects[object].work[26] == 32) {
                objects[object].work[0]++;
                objects[object].work[1] = 80;
                objects[object].work[2] = 3;
            }
            break;
        case 1:
            if (objects[object].work[2] && !(objects[object].age & 15)) {
                slPushUnitMatrix();
                slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                rotate_matrix(objects[object].turn_order, &objects[object].angle);
                if (!(objects[object].work[16] & 16)) {
                    slPushMatrix();
                    slPushMatrix();
                    slTranslate(-0x400000, -0x1E0000, -0xC00000);
                    slGetTranslate(&place);
                    boss4_launch(object, 78, &place, 0, 1);
                    slPopMatrix();
                    slTranslate(-0x400000, 0x620000, -0xC00000);
                    slGetTranslate(&place);
                    boss4_launch(object, 78, &place, 0, 1);
                    slPopMatrix();
                }
                if (!(objects[object].work[16] & 32)) {
                    slPushMatrix();
                    slTranslate(-0x400000, -0x1E0000, 0xC00000);
                    slGetTranslate(&place);
                    boss4_launch(object, 78, &place, 0, 1);
                    slPopMatrix();
                    slTranslate(-0x400000, 0x620000, 0xC00000);
                    slGetTranslate(&place);
                    boss4_launch(object, 78, &place, 0, 1);
                }
                slPopMatrix();
                objects[object].work[2]--;
            }
            objects[object].work[1]--;
            if (!objects[object].work[1])
                objects[object].work[0]++;
            break;
        case 2:
            objects[object].work[26]--;
            if (!objects[object].work[26])
                objects[object].step = 1;
            break;
        }
        break;
    case 4:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[18] = 1;
            objects[object].work[0]++;
            object_destroyed[0] = -1;
            break;
        case 1:
            if (!objects[object].work[18]) {
                objects[object].work[0]++;
                objects[object].work[1] = 0;
                if ((objects[object].work[16] & 192) == 192) {
                    objects[object].work[0]++;
                    objects[object].work[18] = 1;
                }
            }
            break;
        case 2:
            if (!(objects[object].work[1] & 7)) {
                part = objects[object].work[1] >> 3 & 7;
                if (part <= 5) {
                    slPushUnitMatrix();
                    slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                    rotate_matrix(objects[object].turn_order, &objects[object].angle);
                    slCalcPoint(muzzles[part][0], muzzles[part][1], muzzles[part][2], &place);
                    slPopMatrix();
                    if (objects[object].position.y < player.position.y)
                        shoot_snake_laser(&place, objects[object].angle.y, -0x3000);
                    else
                        shoot_snake_laser(&place, objects[object].angle.y, 0x3000);
                }
            }
            if (++objects[object].work[1] > 127) {
                objects[object].work[0]++;
                objects[object].work[18] = 1;
            }
            break;
        case 3:
            if (!objects[object].work[18]) {
                objects[object].step = 1;
                object_destroyed[0] = 0;
            }
            break;
        }
        break;
    case 5:
        if (objects[object].work[16] & 2) {
            objects[object].step = 1;
            break;
        }
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[24] += 2;
            if (objects[object].work[24] == 32) {
                objects[object].work[0]++;
                objects[object].work[1] = 80;
                objects[object].work[2] = 5;
            }
            break;
        case 1:
            if (objects[object].work[2] && !(objects[object].age & 7)) {
                slPushUnitMatrix();
                slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                rotate_matrix(objects[object].turn_order, &objects[object].angle);
                if (objects[object].age & 16) {
                    slTranslate(0xC00000, 0x200000, -0x800000);
                    slGetTranslate(&place);
                    if ((objects[object].work[16] & 196) != 196) {
                        boss4_launch(object, 76, &place, 0, 1);
                        slTranslate(0x400000, 0, 0);
                        slGetTranslate(&place);
                        boss4_launch(object, 76, &place, 0, 1);
                    } else {
                        shoot_snake_laser(&place, objects[object].angle.y, 0x3000);
                        slTranslate(0x400000, 0, 0);
                        slGetTranslate(&place);
                        shoot_snake_laser(&place, objects[object].angle.y, 0x3000);
                    }
                } else {
                    slTranslate(0xC00000, 0x200000, 0x800000);
                    slGetTranslate(&place);
                    if ((objects[object].work[16] & 196) != 196) {
                        boss4_launch(object, 76, &place, 0, 1);
                        slTranslate(0x400000, 0, 0);
                        slGetTranslate(&place);
                        boss4_launch(object, 76, &place, 0, 1);
                    } else {
                        shoot_snake_laser(&place, objects[object].angle.y, 0x3000);
                        slTranslate(0x400000, 0, 0);
                        slGetTranslate(&place);
                        shoot_snake_laser(&place, objects[object].angle.y, 0x3000);
                    }
                }
                slPopMatrix();
                objects[object].work[2]--;
            }
            if (!--objects[object].work[1])
                objects[object].work[0]++;
            break;
        case 2:
            objects[object].work[24] -= 2;
            if (!objects[object].work[24])
                objects[object].step = 1;
            break;
        }
        break;
    default:
        if (objects[object].work[4] > 0)
            objects[object].work[4]--;
        switch (objects[object].work[0]) {
        case 0:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 7;
            }
            break;
        case 1:
            if (!(objects[object].age & 7)) {
                objects[object].work[16] |= 1 << objects[object].work[1];
                objects[object].work[1]--;
                if (objects[object].work[1] <= 0) {
                    objects[object].work[0]++;
                    objects[object].work[1] = 80;
                }
            }
            break;
        case 2:
            objects[object].work[1]--;
            if (!objects[object].work[1]) {
                objects[object].work[16] |= 1;
                start_color_offset_fade(0, 16, 8, colors[1], colors[2]);
                start_color_offset_fade(1, 64, 8, colors[1], colors[0]);
                objects[object].work[0]++;
                objects[object].work[1] = 48;
            }
            break;
        case 3:
            objects[object].work[1]--;
            if (!objects[object].work[1]) {
                gauge.column = 10;
                gauge.row = 2;
                gauge.length = 19;
                clear_gauge(gauge);
                free_object_parts(object);
                start_color_offset_fade(0, 16, 8, colors[2], colors[1]);
                start_color_offset_fade(1, 64, 8, colors[0], colors[1]);
                if (!data_06021FC4)
                    data_060235E6 = 1;
                camera = 0;
                return;
            }
            break;
        }
        if (objects[object].work[0] && objects[object].work[0] <= 2) {
            if (!(objects[object].age & 3)) {
                part = new_object(15, &objects[object].matrix.place, 0x8006, 1);
                if (part >= 0) {
                    objects[part].sprite_scale = 0x80000;
                    objects[part].work[3] = 512;
                    objects[part].work[4] = 128;
                    objects[part].work[5] = 512;
                    objects[part].work[11] = 512;
                    objects[part].work[12] = 128;
                    objects[part].work[13] = 512;
                }
            }
            if (!(objects[object].age & 7)) {
                part = new_object(69, &objects[object].position, 32, 1);
                if (part >= 0) {
                    objects[part].work[3] = 512;
                    objects[part].work[4] = 128;
                    objects[part].work[5] = 512;
                }
            }
        }
        cameras[2].yaw -= 64;
        cameras[2].roll -= 32;
        if (cameras[2].distance > 0x800000)
            cameras[2].distance -= 0x10000;
        break;
    }
    angles_to_vector(objects[object].angle.y, 0, objects[object].work[4] << 16, &step);
    objects[object].speed.x = step.x;
    objects[object].speed.z = step.z;
    height = objects[object].position.y - player.position.y;
    if (height < 0)
        height = -height;
    if (height > 0x2000000) {
        if (objects[object].position.y < player.position.y) {
            if (objects[object].speed.y < 0x80000)
                objects[object].speed.y += 0x8000;
        } else {
            if (objects[object].speed.y > -0x80000)
                objects[object].speed.y -= 0x8000;
        }
    } else
        slow_down_y(object, 0x8000);
    place.y = objects[object].position.y + objects[object].speed.y;
    if (place.y > -0x2000000) {
        objects[object].speed.y = 0;
        objects[object].position.y = -0x2000000;
    }
    if (place.y < -0x6000000) {
        objects[object].speed.y = 0;
        objects[object].position.y = -0x6000000;
    }
    objects[object].position.x += objects[object].speed.x;
    objects[object].position.y += objects[object].speed.y;
    objects[object].position.z += objects[object].speed.z;
    targets[0].x = objects[object].position.x;
    targets[0].unknown_08 = objects[object].position.y;
    targets[0].z = objects[object].position.z;
    if (objects[object].step > 0) {
        if (!--objects[object].work[6]) {
            get_angles_to_player(&objects[object].position, angles);
            objects[object].work[5] = angles[0];
            objects[object].work[6] = slRandom() & 127 | 128;
        }
        value = objects[object].angle.y - objects[object].work[5];
        if (value < 0)
            value = -value;
        if (value < 0x1000) {
            if (objects[object].work[4] < 10)
                objects[object].work[4]++;
        } else {
            if (objects[object].work[4] > 0)
                objects[object].work[4]--;
        }
        if (objects[object].step != 4) {
            if (boss4_range(object) < 2)
                objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[5], 96);
            else
                objects[object].angle.y = turn_angle_smooth(objects[object].angle.y, objects[object].work[5]);
        }
    }
    if (objects[object].step > 0) {
        boss4_make_matrices(object);
        boss4_place_guns(object);
    }
    if (objects[object].work[18]) {
        boss4_change_shape(object, objects[object].work[19], objects[object].work[20]);
        objects[object].work[20]++;
        if (objects[object].work[20] == 33) {
            objects[object].work[18] = 0;
            objects[object].work[19] ^= 1;
            objects[object].work[20] = 0;
        }
    }
    if (objects[object].step >= 0) {
        part = object;
        i = 0;
        for (; part >= 0; part = objects[part].after) {
            if (objects[part].life)
            {
                if (objects[part].life < 0)
                    i += objects[part].life & 0x7FFF;
                else
                    i += objects[part].life;
            }
        }
        gauge.column = 10;
        gauge.row = 2;
        gauge.length = 19;
        gauge.color = 0;
        gauge.amount = slDivFX(0x17000000, i << 16);
        draw_gauge(gauge);
    }
    part = object;
    for (i = 0; i <= 7; i++) {
        switch (objects[object].work[28]) {
        case 0:
            if (!objects[object].life || objects[part].work[16] >> i & 1) {
                boss4_part_falls(object);
                objects[part].work[16] |= 1 << i;
            }
            break;
        case 1:
            if (boss4_part_falls(object))
                objects[object].work[28] = -1;
            break;
        }
        object = objects[object].after;
    }
    object = part;
    object = objects[object].after;
    if (objects[object].life < 0 && objects[part].work[16] & 4) {
        objects[object].life &= 0x7FFF;
        boss4_tentacles_off = -1;
    }
    object = objects[object].after;
    if (objects[object].life < 0 && (objects[part].work[16] & 192) == 192) {
        objects[object].life &= 0x7FFF;
        objects[object].work[0] = 1;
        objects[object].work[1] = 1;
        boss4_tentacles_off = 0;
    }
    if ((objects[part].work[16] & 196) == 192) {
        if (objects[object].work[0]) {
            i = new_object(68, &objects[object].position, part, 1);
            if (i >= 0) {
                objects[i].parent = object;
                objects[i].position.x = 0;
                objects[i].position.y = 0;
                objects[i].position.z = -0x280000;
                objects[i].work[31] = 2;
                objects[object].work[0]--;
            }
        }
        if (objects[object].work[1]) {
            i = new_object(68, &objects[object].position, part, 1);
            if (i >= 0) {
                objects[i].parent = object;
                objects[i].position.x = 0;
                objects[i].position.y = 0;
                objects[i].position.z = 0x280000;
                objects[i].work[31] = 2;
                objects[object].work[1]--;
            }
        }
    }
    object = objects[object].after;
    if (!objects[object].step && objects[part].step >= 0) {
        if (objects[object].life < 0 && objects[part].work[16] == 246) {
            objects[object].flags |= 32;
            objects[object].life &= 0x7FFF;
            objects[object].work[0] = 3;
            objects[object].work[1] = 3;
            boss4_tentacles_off = 0;
        }
        if (objects[part].work[16] == 246) {
            if (objects[object].work[0]) {
                i = new_object(68, &objects[object].position, part, 1);
                if (i >= 0) {
                    objects[i].parent = part;
                    objects[i].position.x = -0x528000;
                    objects[i].position.y = 0x230000;
                    objects[i].position.z = -0xA68000;
                    objects[i].work[31] = 3;
                    objects[object].work[0]--;
                }
            }
            if (objects[object].work[1]) {
                i = new_object(68, &objects[object].position, part, 1);
                if (i >= 0) {
                    objects[i].parent = part;
                    objects[i].position.x = -0x528000;
                    objects[i].position.y = 0x230000;
                    objects[i].position.z = 0xA68000;
                    objects[i].work[31] = 3;
                    objects[object].work[1]--;
                }
            }
        }
        if (!object_destroyed[255] && (u16)objects[object].life < 512) {
            say_line(3, 1);
            object_destroyed[255] = 1;
        }
        if (!objects[object].life) {
            objects[part].step = -1;
            objects[part].work[0] = 0;
            objects[part].work[1] = 128;
            kill_objects_from_kind(65);
            clear_shots();
            for (i = objects[object].root; i >= 0; i = objects[i].after)
                objects[i].hit_by &= 0x7F7F;
            camera = 2;
            cameras[2].position.x = objects[part].position.x;
            cameras[2].position.y = objects[part].position.y;
            cameras[2].position.z = objects[part].position.z;
            cameras[2].distance = 0x4000000;
            cameras[2].height = 0;
            cameras[3].position.x = 0;
            cameras[2].yaw = -0x1000;
            cameras[2].yaw = slRandom();
            cameras[2].roll = 512;
            new_object(7, &objects[part].position, 0, 1);
            targets[0].on = 0;
            boss4_tentacles_off = -1;
        }
    }
    object = objects[object].after;
    if (objects[object].life < 0 && objects[part].work[16] & 2)
        objects[object].life &= 0x7FFF;
    object = objects[object].after;
    if (objects[object].life < 0 && objects[part].work[16] & 2)
        objects[object].life &= 0x7FFF;
    object = objects[object].after;
    object = objects[object].after;
    object = objects[object].after;
    for (i = 0; object >= 0; object = objects[object].after, i++) {
        if (!objects[object].work[28]) {
            if (objects[part].step != 4) {
                if (i <= 3) {
                    if (i <= 1) {
                        if (i & 1)
                            objects[object].angle.x = objects[part].work[24] << 8;
                        else
                            objects[object].angle.x = -objects[part].work[24] << 8;
                    } else {
                        if (i & 1)
                            objects[object].angle.x = -objects[part].work[25] << 8;
                        else
                            objects[object].angle.x = objects[part].work[25] << 8;
                    }
                } else {
                    if (!(i & 1))
                        objects[object].angle.z = objects[part].work[26] << 8;
                    else
                        objects[object].angle.z = -objects[part].work[26] << 8;
                }
            }
            if (objects[objects[object].work[31]].work[28] < 0) {
                objects[object].hidden = -1;
                objects[object].work[28] = -1;
            }
        }
    }
}
