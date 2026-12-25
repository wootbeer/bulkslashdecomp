/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct { s16 flags, hit, matrix_flags, hit_by; u16 kind; s16 number; u8 damage_type, shape; u16 radius, height; s16 step; FIXED position[3], speed[3], offset[3], hit_from[3], scale[3]; s16 middle[3]; u16 turn_order; s16 angle[3]; u8 parts, root; s8 before, after; u8 index, parent; s16 hidden; u16 model, frame; s16 sprite_flags; u16 color; ANGLE sprite_angle; FIXED sprite_scale; s16 life; u16 points, age, unknown_7A; s16 argument; u16 damage; FIXED matrix[4][3]; s16 work[32]; } ObjectArrays;
extern void boss_bend_tube(), boss_clear_pose(), boss_keep_pose(), boss_pose_task(), boss_set_pose(), boss_turn_head(), draw_boss_gauge(), slInversMatrix(), slLoadTranslate();
extern s32 abs(), angles_between(), angles_to_vector(), boss_lose_part(), clear_shots(), collide_with_map(), distance(), distance_to_player(), free_object_parts(), get_angles_to_player(), kill_all_objects(), load_map_around(), music_play_after(), new_object(), new_shot(), rotate_matrix(), say_line(), section_load_later(), slCalcPoint(), slMulFX(), slPopMatrix(), slPushUnitMatrix(), slRandom(), sound_change_map_end(), sound_change_map_start(), sound_play_at_2(), start_color_fade(), start_color_offset_fade(), stop_stage_fades(), turn_angle();
extern Camera cameras[4];
extern ObjectArrays objects[112];
extern Player player;
extern u16 strength;
extern Target targets[16];
extern u8 building_hidden[];
extern u16 camera_wanted;
extern s16 debug_on;
extern s16 no_disc;
extern s16 stage_over;
extern s8 boss_parts_hidden[];
extern s8 boss_light;
extern s8 boss_unused;
extern s8 object_destroyed[];
extern s32 points_to_add;
extern s16 second_battle;
extern s16 section_loading;
extern s16 sound_map_change[];
void obj_boss_stage_3(u8 object)
{
    s16 angles[2];
    s32 step[3], move[3], place[3], head[3];
    s32 slots[24] = { 1, 0, 10, 1, 12, 2, 19, 3, 2, 4, 5, 5, 6, 6, 9, 7, 11, 8, 20, 9, 21, 10, -1, 15 };
    s32 offsets[3][3] = { { -255, -255, -255 }, { 0, 0, 0 }, { 255, 255, 255 } };
    s16 parts[22][14] = {
        { 0, 96, 0, 0, 0, 13, 0, 0, 0, 0, 48, 384, 2048, 5000 },
        { 0, 96, 0, 0, 0, 15, 0, 0, 0, 0, 48, 384, 4096, 0 },
        { 1, 97, 24, -14, 32, 15, 0, 0, 0, 0, 24, 384, -1, 0 },
        { 2, 98, 14, 36, 56, 15, 0, 0, 0, -1, 48, 160, 0, 0 },
        { 3, 99, 0, 28, 0, 15, 0, 0, 0, 0, 24, 200, -1, 0 },
        { 4, 100, 0, 72, 0, 15, 0, 0, 0, -1, 32, 48, 0, 0 },
        { 1, 113, 24, -14, -32, 15, 0, 0, 0, 0, 24, 384, -1, 0 },
        { 6, 114, 14, 36, -56, 15, 0, 0, 0, -1, 48, 160, 0, 0 },
        { 7, 115, 0, 28, 0, 15, 0, 0, 0, 0, 24, 200, -1, 0 },
        { 8, 116, 0, 72, 0, 15, 0, 0, 0, -1, 32, 48, 0, 0 },
        { 1, 101, 54, -20, 0, 7, 0, 16384, 0, -1, 32, 48, -1, 0 },
        { -1, 102, -64, 236, 0, 13, 0, 0, 0, 0, 80, 400, 4096, 0 },
        { -1, 103, 100, -100, 0, 11, 0, 0, 0, -1, 48, 48, -1, 0 },
        { -1, 103, 0, -16, 0, 11, 0, 0, 0, -1, 48, 48, -1, 0 },
        { -1, 103, 0, -16, 0, 11, 0, 0, 0, -1, 48, 48, -1, 0 },
        { -1, 103, 0, -16, 0, 11, 0, 0, 0, -1, 48, 48, -1, 0 },
        { -1, 103, 0, -16, 0, 11, 0, 0, 0, -1, 48, 48, -1, 0 },
        { -1, 103, 0, -16, 0, 11, 0, 0, 0, -1, 48, 48, -1, 0 },
        { -1, 103, 0, -16, 0, 11, 0, 0, 0, -1, 48, 48, -1, 0 },
        { -1, 103, 0, -16, 0, 11, 0, 0, 0, -1, 48, 48, -1, 0 },
        { 11, 109, 0, 0, 0, 0, 0, 0, 0, 0, 56, 384, 1024, 2500 },
        { 11, 110, 0, 0, 0, 0, 0, 0, 0, 0, 56, 384, 1024, 2500 }
    };
    s32 part, i, k, value, ratio, light;
    s16 *work;
    ObjectArrays *boss;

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
        objects[object].work[0] = 0;
        start_color_fade(1, 0xD00, 0x1400, 0x100, 0, 0);
        objects[object].flags |= 0x8000;
        objects[object].position[0] = 0x2D000000;
        objects[object].position[1] = -0x1200000;
        objects[object].position[2] = 0x2D200000;
        objects[object].hidden = 1;
        part = object;
        for (i = 0; i < objects[object].parts; i++) {
            value = parts[i][0];
            if (value < 0)
                objects[part].matrix_flags |= 0x8080;
            else
                objects[part].parent = value;
            objects[part].model = parts[i][1];
            if (i) {
                objects[part].position[0] = parts[i][2] << 16;
                objects[part].position[1] = parts[i][3] << 16;
                objects[part].position[2] = parts[i][4] << 16;
                if (value < 0) {
                    objects[part].position[0] += objects[object].position[0];
                    objects[part].position[1] += objects[object].position[1];
                    objects[part].position[2] += objects[object].position[2];
                }
                objects[part].angle[0] = parts[i][6];
                objects[part].angle[1] = parts[i][7];
                objects[part].angle[2] = parts[i][8];
                k = 0;
                while ((value = slots[k++]) >= 0) {
                    if (value == i)
                        break;
                    k++;
                }
                work = objects[object].work;
                value = slots[k];
                work[value] = part;
                objects[part].work[0] = value;
                objects[part].argument = i;
            }
            objects[part].turn_order = parts[i][5];
            value = parts[i][9];
            if (value >= 0) {
                objects[part].shape = value;
                objects[part].hit_by |= 0x8080;
                if ((objects[part].life = parts[i][12]) > 0) {
                    objects[part].points = parts[i][13];
                    objects[part].flags |= 0x140;
                }
                if (!objects[part].index)
                    objects[part].hit_by = 0;
            }
            objects[part].radius = parts[i][10];
            objects[part].height = parts[i][11];
            objects[part].flags |= 0x140;
            objects[part].hidden = 1;
            part = objects[part].after;
        }
        part = objects[object].work[9];
        objects[part].offset[2] = -80;
        part = objects[object].work[10];
        objects[part].offset[2] = 96;
        objects[object].angle[1] = objects[object].work[24] = -0x4000;
        part = objects[object].work[8];
        objects[part].angle[1] = objects[part].work[2] = -0x4000;
        part = objects[object].work[0];
        objects[part].flags |= 32;
        part = objects[object].work[8];
        objects[part].flags |= 32;
        objects[part].work[18] = 768;
        objects[part].work[19] = 512;
        boss_set_pose(object, 1);
        boss_clear_pose(object);
        objects[object].step = 0;
        objects[object].unknown_7A = 0;
        objects[object].work[26] = 512;
        part = objects[object].work[8];
        objects[part].work[8] = (u32)objects[object].position[0] >> 16;
        objects[part].work[9] = (u32)objects[object].position[1] >> 16;
        objects[part].work[10] = (u32)objects[object].position[2] >> 16;
        objects[part].work[11] = 8;
        objects[part].work[12] = 4;
        objects[part].work[13] = 8;
        objects[part].speed[0] = slMulFX(slRandom(), 0x80000);
        objects[part].speed[1] = slMulFX(slRandom(), 0x40000);
        objects[part].speed[2] = slMulFX(slRandom(), 0x80000);
        stop_stage_fades();
        start_color_fade(4, 0xD0E, 0x140E, 1, 0, 16);
        start_color_fade(4, 0xD1E, 0x141E, 1, 0, 8);
        start_color_fade(4, 0xD2D, 0x142D, 1, 0, 15);
        start_color_fade(4, 0xD2E, 0x142E, 1, 0, 7);
        start_color_fade(4, 0xD3E, 0x143E, 1, 0, 17);
        start_color_fade(4, 0xD4E, 0x144E, 1, 0, 9);
        for (part = 0; part <= 15; part++)
            targets[part].on = 0;
        boss_unused = 1;
        return;
    }
    boss = &objects[object];
    if (!objects[object].work[31]) {
        part = objects[object].work[0];
        i = objects[part].life - 0x1000;
        objects[part].life = 0x1000;
        part = objects[object].work[8];
        i += objects[part].life - 0x1000;
        objects[part].life = 0x1000;
        objects[object].life += i;
        if (objects[object].life > 0) {
            draw_boss_gauge(object, 2048);
            targets[0].on = -1;
            targets[0].number = 8;
            targets[0].x = objects[object].position[0];
            targets[0].unknown_08 = objects[object].position[1];
            targets[0].z = objects[object].position[2];
            object_destroyed[8] = 0;
            if (objects[object].life < 512 && object_destroyed[16]) {
                say_line(3, 1);
                object_destroyed[16] = 0;
            }
        } else {
            for (part = object; part >= 0; part = objects[part].after)
                objects[part].life = 0;
            objects[object].step = 8;
            objects[object].unknown_7A = 0;
            objects[object].work[31] = 1;
            draw_boss_gauge(0, -1);
            targets[0].on = 0;
            points_to_add += objects[object].points;
            kill_all_objects();
            clear_shots();
        }
        objects[object].work[9] = boss_lose_part(object, objects[object].work[9]);
        objects[object].work[10] = boss_lose_part(object, objects[object].work[10]);
    }
    object = objects[object].work[8];
    objects[object].age++;
    if (objects[object].angle[1] != objects[object].work[2] || objects[object].angle[2] != objects[object].work[3]) {
        objects[object].angle[1] = turn_angle(objects[object].angle[1], objects[object].work[2], objects[object].work[18]);
        objects[object].angle[2] = turn_angle(objects[object].angle[2], objects[object].work[3], objects[object].work[19]);
    }
    angles_to_vector(objects[object].angle[1], objects[object].angle[2], objects[object].work[4] << 16, place);
    place[0] >>= 3;
    place[1] >>= 3;
    place[2] >>= 3;
    ratio = objects[object].work[8] * 8;
    if (ratio > 0xE000)
        ratio = 0xE000;
    for (part = 0; part <= 2; part++) {
        place[part] = slMulFX(objects[object].speed[part] >> 3, ratio) + slMulFX(place[part], 0x10000 - ratio);
        objects[object].speed[part] = (objects[object].speed[part] * 7 >> 3) + place[part];
    }
    head[0] = objects[object].position[0];
    head[1] = objects[object].position[1] - 0x580000;
    head[2] = objects[object].position[2];
    step[0] = objects[object].speed[0];
    step[1] = (objects[object].work[16] << 16) + objects[object].speed[1];
    step[2] = objects[object].speed[2];
    if (step[0] || step[1] || step[2]) {
        part = objects[object].step;
        if (objects[part].step)
            collide_with_map(head, step, 128, 16);
        move[0] = objects[object].speed[0];
        move[1] = (objects[object].work[16] << 16) + objects[object].speed[1];
        move[2] = objects[object].speed[2];
        if (objects[part].step)
            collide_with_map(objects[object].position, move, 128, 96);
        objects[object].position[0] += move[0];
        objects[object].position[1] += move[1];
        objects[object].position[2] += move[2];
    }
    i = 0;
    if (abs(step[0]) > abs(move[0]))
        i = 1;
    if (abs(step[2]) > abs(move[2]))
        i = 1;
    if (i) {
        if (objects[object].work[16] > -16)
            objects[object].work[16] -= 2;
        if (objects[object].speed[1] > 0)
            objects[object].speed[1] -= 0x20000;
    } else if (objects[object].work[16] < 0)
        objects[object].work[16]++;
    slPushUnitMatrix();
    rotate_matrix(2, objects[object].angle);
    slInversMatrix();
    slCalcPoint(objects[object].speed[0], 0, objects[object].speed[2], place);
    slPopMatrix();
    objects[object].angle[0] = -place[2] >> 7;
    if (objects[object].angle[0] < -0x3000)
        objects[object].angle[0] = -0x3000;
    if (objects[object].angle[0] > 0x3000)
        objects[object].angle[0] = 0x3000;
    if (objects[object].work[8])
        objects[object].work[8] -= 128;
    object = objects[object].root;
    part = objects[object].work[8];
    slPushUnitMatrix();
    slLoadTranslate(objects[part].position[0], objects[part].position[1], objects[part].position[2]);
    rotate_matrix(7, objects[part].angle);
    slCalcPoint(0x320000, -0xC80000, 0, place);
    slPopMatrix();
    place[0] -= objects[object].position[0];
    place[1] -= objects[object].position[1];
    place[2] -= objects[object].position[2];
    for (i = 0; i <= 2; i++) {
        if (abs(place[i]) < 0x200000)
            place[i] >>= 4;
        else
            place[i] += place[i] > 0 ? -0x200000 : 0x200000;
        objects[object].position[i] += place[i];
    }
    part = objects[object].work[1];
    switch (objects[object].step) {
    case 0:
        if (!objects[object].unknown_7A) {
            boss_clear_pose(object);
            objects[object].work[16] = 1;
            objects[object].work[18] = 128;
            objects[object].unknown_7A++;
            objects[object].age = 0;
            camera_wanted = 2;
            cameras[2].distance = 0x2800000;
            cameras[2].height = 0;
            cameras[2].pitch = 0;
            cameras[2].yaw = slRandom() & 0xFF00;
            cameras[2].roll = -0x2000;
            cameras[2].position.x = objects[object].position[0];
            cameras[2].position.y = objects[object].position[1];
            cameras[2].position.z = objects[object].position[2];
            new_object(68, objects[object].position, 0, 0);
        }
        if (objects[object].age == 32) {
            for (part = objects[object].after; part >= 0; part = objects[part].after)
                objects[part].hidden = 0;
            for (part = 0; part <= 255; part++)
                building_hidden[part] = boss_parts_hidden[part];
            load_map_around();
        }
        if (objects[object].age == 128) {
            cameras[2].distance = 0x2000000;
            object_destroyed[0] = 64;
            objects[part].work[4] = 16;
            objects[part].work[8] = 0x1000;
        }
        if (objects[object].age < 128) {
            cameras[2].yaw += 128;
            cameras[2].roll += 64;
            cameras[2].distance -= 0x10000;
        }
        if (objects[object].age == 192) {
            objects[object].step = 2;
            objects[object].unknown_7A = 0;
        }
        break;
    case 2:
        part = objects[object].work[8];
        if (!objects[object].unknown_7A) {
            objects[object].unknown_7A++;
            objects[object].age = 0;
            boss_clear_pose(object);
            objects[object].work[16] = 11;
            objects[object].work[18] = 256;
            objects[part].work[4] = 16;
            objects[object].work[26] = 768;
            objects[object].work[28] = 0;
            objects[object].work[29] = 0x4000;
        }
        i = (0xC000 - strength >> 9) + 16;
        if (objects[object].work[29] > i) {
            objects[object].work[29] = 0;
            angles_to_vector(-player.yaw - -(((slRandom() - 0x8000) << 14 >> 16) + 0x4000), (s16)(slRandom() - 0x8000 >> 4), slRandom() * 0x300 + 0x2000000, place);
            objects[part].work[5] = (u32)place[0] >> 16;
            objects[part].work[6] = (u32)(place[1] + 0x600000) >> 16;
            objects[part].work[7] = (u32)place[2] >> 16;
            objects[part].work[4] = 24;
            objects[part].work[8] = 0x1800 - (strength >> 4);
        }
        place[0] = (objects[part].work[5] << 16) + player.position.x;
        place[1] = (objects[part].work[6] << 16) + player.position.y;
        place[2] = (objects[part].work[7] << 16) + player.position.z;
        move[0] = move[1] = move[2] = 0;
        collide_with_map(place, move, 128, 96);
        objects[part].work[4] = distance(objects[part].position, place) >> 16 >> 4;
        if (objects[part].work[4] > 32)
            objects[part].work[4] = 48;
        angles_between(objects[part].position, place, angles);
        objects[part].work[2] = angles[0];
        objects[part].work[3] = angles[1] >> 1;
        if (objects[object].age > 32 && objects[object].age & 16 && objects[object].age & 1) {
            i = objects[object].work[5];
            new_shot(3, objects[i].matrix[3], 0, angles[0], angles[1]);
            i = objects[object].work[7];
            new_shot(3, objects[i].matrix[3], 0, angles[0], angles[1]);
            sound_play_at_2(29, objects[object].position);
        }
        get_angles_to_player(objects[object].position, &objects[object].work[24]);
        if (objects[object].age > 255) {
            objects[object].step = 3;
            objects[object].unknown_7A = 0;
        }
        objects[object].work[29]++;
        break;
    case 3:
        part = objects[object].work[8];
        if (!objects[object].unknown_7A) {
            objects[object].unknown_7A++;
            objects[object].age = 0;
            boss_clear_pose(object);
            objects[object].work[16] = 7;
            objects[object].work[18] = 192;
            objects[part].work[4] = 0;
            objects[part].work[8] = 0x2000;
            objects[object].work[26] = 1536;
            objects[object].work[28] = 0;
        }
        if (objects[object].work[17] < 0) {
            if (objects[object].work[16] == 8) {
                i = objects[object].work[5];
                new_shot(16, objects[i].matrix[3], 0, objects[object].angle[1], objects[object].angle[2]);
            }
            if (!objects[object].work[28])
                objects[object].work[29] = objects[object].angle[1];
            objects[object].work[28]++;
            if (objects[object].work[28] <= 8)
                objects[object].unknown_7A = 0xFFFF;
            else if (objects[object].work[16] == 8) {
                boss_clear_pose(object);
                objects[object].work[16] = 0;
                objects[object].work[18] = 256;
            } else {
                if (distance_to_player(objects[part].position) < 0x4000000)
                    objects[object].step = 4;
                else
                    objects[object].step = 2;
                objects[object].unknown_7A = 0;
            }
        } else if (objects[object].work[16] == 7) {
            get_angles_to_player(objects[object].position, angles);
            objects[object].work[24] = angles[0];
            objects[object].work[25] = angles[1];
            objects[part].work[2] = angles[0];
            objects[part].work[3] = 0;
        }
        if ((s16)objects[object].unknown_7A < 0) {
            objects[object].unknown_7A = 1;
            get_angles_to_player(objects[object].position, angles);
            objects[object].work[24] = objects[object].work[29] + (slRandom() - 0x8000 >> 3);
            objects[object].work[25] = angles[1] + (slRandom() - 0x8000 >> 3);
            objects[object].work[26] = 0x7000;
            boss_set_pose(object, 7);
            boss_clear_pose(object);
            objects[object].work[16] = 8;
            objects[object].work[18] = 1024;
        }
        break;
    case 4:
        part = objects[object].work[8];
        if (!objects[object].unknown_7A) {
            objects[object].unknown_7A++;
            objects[object].age = 0;
            boss_clear_pose(object);
            objects[object].work[16] = 5;
            objects[object].work[18] = 256;
            objects[object].work[20] = 6;
            objects[object].work[21] = 512;
            objects[part].work[4] = 0;
            objects[part].work[8] = 0x800;
            objects[part].work[2] = objects[object].work[24];
            objects[part].work[3] = 0;
            objects[object].work[25] = 0;
            objects[object].work[26] = 1024;
        }
        if (objects[object].work[17] < 0) {
            if (objects[object].work[16] == 6) {
                new_object(68, objects[object].position, 0, 0);
                boss_clear_pose(object);
                objects[object].work[16] = 1;
                objects[object].work[18] = 32;
            } else {
                objects[object].step = 2;
                objects[object].unknown_7A = 0;
            }
        }
        break;
    case 8:
        switch (objects[object].unknown_7A) {
        case 0:
            boss_keep_pose(object);
            objects[object].work[17] = -1;
            boss_clear_pose(object);
            objects[object].work[16] = 11;
            objects[object].work[18] = 32;
            objects[object].work[25] = -0x3000;
            objects[object].work[26] = 96;
            part = objects[object].work[8];
            objects[part].work[3] = objects[part].angle[2];
            objects[part].work[8] = objects[part].work[4] = 0;
            objects[part].speed[0] = objects[part].speed[1] = objects[part].speed[2] = 0;
            objects[part].work[16] = objects[part].work[17] = objects[part].work[18] = 0;
            objects[object].unknown_7A++;
            objects[object].age = 0;
            camera_wanted = 2;
            cameras[2].position.x = objects[object].position[0];
            cameras[2].position.y = objects[object].position[1];
            cameras[2].position.z = objects[object].position[2];
            cameras[2].distance = 0x3000000;
            cameras[2].height = 0;
            cameras[3].position.x = 0;
            cameras[2].yaw = -0x1000;
            cameras[2].yaw = slRandom();
            cameras[2].roll = 512;
            light = new_object(7, objects[object].position, 0, 0);
            boss_light = light;
            break;
        case 1:
            if (objects[object].age == 64) {
                start_color_offset_fade(0, 16, 4, offsets[1], offsets[2]);
                start_color_offset_fade(1, 64, 4, offsets[1], offsets[0]);
                objects[object].unknown_7A++;
                objects[object].age = 0;
            }
            break;
        case 2:
            if (objects[object].age > 128) {
                start_color_offset_fade(0, 16, 32, offsets[2], offsets[1]);
                start_color_offset_fade(1, 64, 32, offsets[0], offsets[1]);
                part = boss_light;
                if (part >= 0) {
                    free_object_parts(part);
                    boss_light = -1;
                }
                free_object_parts(object);
                if (!debug_on)
                    stage_over = 1;
                camera_wanted = 0;
                return;
            }
            break;
        }
        cameras[2].yaw -= 128;
        cameras[2].roll -= 16;
        if (cameras[2].distance > 0x1000000)
            cameras[2].distance -= 0x10000;
        if (objects[object].age & 3) {
            place[0] = (slRandom() - 0x8000) * 96 + objects[object].position[0];
            place[1] = (slRandom() - 0x8000) * 64 + objects[object].position[1];
            place[2] = (slRandom() - 0x8000) * 96 + objects[object].position[2];
            i = new_object(15, place, slRandom() & 0x3000 | 1, 0);
            if (i >= 0) {
                objects[i].work[0] = slRandom();
                objects[i].work[1] = slRandom() & 0x1FFF;
                objects[i].work[2] = 24;
            }
        }
        break;
    }
    objects[object].angle[1] = turn_angle(objects[object].angle[1], objects[object].work[24], objects[object].work[26]);
    objects[object].angle[2] = turn_angle(objects[object].angle[2], objects[object].work[25], objects[object].work[26]);
    boss_pose_task(object);
    boss_turn_head(object);
    boss_bend_tube(object, objects[object].work[8], objects[object].work[2]);
    if (object_destroyed[0]) {
        cameras[2].position.x = objects[object].position[0];
        cameras[2].position.y = objects[object].position[1];
        cameras[2].position.z = objects[object].position[2];
        cameras[2].yaw = objects[object].angle[1] - 0x8000;
        cameras[2].roll -= 32;
        cameras[2].distance -= 0x40000;
        object_destroyed[0]--;
        if (!object_destroyed[0])
            camera_wanted = 0;
    }
}


