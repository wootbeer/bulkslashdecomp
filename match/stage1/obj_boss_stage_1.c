/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 start_color_offset_fade();
extern s32 start_color_fade();
extern s32 sound_change_map_end();
extern s32 slSin();
extern s32 slRandom();
extern s32 slPushMatrix();
extern s32 slPopMatrix();
extern s32 slMulFX();
extern s32 slCos();
extern s32 section_load_later();
extern s32 say_line();
extern s32 new_object();
extern s32 music_play_after();
extern s32 free_object_parts();
extern void draw_boss1_gauge();
extern s32 clear_shots();
extern s32 boss_side_of_player();
extern void boss1_walk_leg();
extern s32 boss1_turret();
extern void boss1_launch_missile();
extern void boss1_hang_leg();
extern s32 boss1_check_sides();
extern s32 boss1_check_ahead();
extern s32 boss1_break_part();
extern void boss1_belly_gun();
extern s32 angles_to_vector();
extern s32 angles_between();
extern Target targets[16];
extern Player player;
extern Object objects[112];
extern Camera cameras[4];
extern s32 sound_change_map_start();
extern s32 stop_stage_fades();
extern s8 boss1_flash, boss1_leap_step, boss1_unused, object_destroyed[];
extern s16 debug_on, no_disc, stage_over, second_battle, section_loading, sound_map_change[];
extern u16 camera_wanted;
void obj_boss_stage_1(u8 number)
{
    Vector place, unused;
    ANGLE angles[2];
    Vector colors[3] = {
        { -255, -255, -255 },
        { 0, 0, 0 },
        { 255, 255, 255 }
    };
    struct { s16 parent, model, x, y, z, turn_order, angle_x, angle_y, angle_z, shape, radius, height, life, points; } parts[30] = {
        { 0, 100, 0, 0, 0, 2, 0, 0, 0, -1, 48, 384, 0, 0 },
        { 0, 96, 0, 0, 174, 0, 0, 0, 0, 0, 56, 384, -1, 0 },
        { 0, 101, 0, 0, -164, 0, 0, 0, 0, 0, 48, 384, -1, 0 },
        { 1, 98, 0, -96, -171, 2, 0, 0, 0, 0, 48, 384, 2048, 5000 },
        { 3, 97, 0, -22, 14, 0, 0, 0, 0, 0, 24, 160, 128, 100 },
        { 1, 104, 79, -35, 53, 0, 0, 0, 0, 0, 32, 384, 128, 200 },
        { 1, 105, -79, -35, 53, 0, 0, 0, 0, 0, 32, 384, 128, 200 },
        { 1, 102, 43, -123, 36, 0, 0, 0, 0, 0, 32, 384, 512, 1000 },
        { 1, 114, -43, -123, 36, 0, 0, 0, 0, 0, 32, 384, 512, 1000 },
        { 1, 99, 0, 53, -162, 2, 0, 0, 0, 0, 96, 384, 48, 2000 },
        { 0, 113, -260, 260, -126, 2, 0, 0, 0, 0, 24, 256, -1, 0 },
        { 10, 106, 42, -174, 0, 3, 0, 0, 0, 1, 32, 104, -1, 0 },
        { 0, 103, -23, 21, -126, 7, 0, 0, 0, -1, 0, 320, 0, 0 },
        { 0, 113, 260, 260, -126, 2, 0, 0, 0, 0, 24, 256, -1, 0 },
        { 13, 106, 42, -174, 0, 3, 0, 0, 0, 1, 32, 104, -1, 0 },
        { 0, 103, 23, 21, -126, 7, 0, 0, 0, -1, 0, 320, 0, 0 },
        { 0, 113, -260, 260, 126, 2, 0, 0, 0, 0, 24, 256, -1, 0 },
        { 16, 106, 42, -174, 0, 3, 0, 0, 0, 1, 32, 104, -1, 0 },
        { 0, 103, -23, 21, 126, 7, 0, 0, 0, -1, 0, 320, 0, 0 },
        { 0, 113, 260, 260, 126, 2, 0, 0, 0, 0, 24, 256, -1, 0 },
        { 19, 106, 42, -174, 0, 3, 0, 0, 0, 2, 32, 104, -1, 0 },
        { 0, 103, 23, 21, 126, 7, 0, 0, 0, -1, 0, 320, 0, 0 },
        { 10, 115, 0, -16, 0, 7, 0, 0, 0, 0, 32, 160, 128, 50 },
        { 13, 115, 0, -16, 0, 7, 0, 0, 0, 0, 32, 160, 128, 50 },
        { 16, 115, 0, -16, 0, 7, 0, 0, 0, 0, 32, 160, 128, 50 },
        { 19, 115, 0, -16, 0, 7, 0, 0, 0, 0, 32, 160, 128, 50 },
        { 11, 115, 0, -144, 0, 7, 0, 0, 0, 0, 32, 160, 128, 50 },
        { 14, 115, 0, -144, 0, 7, 0, 0, 0, 0, 32, 160, 128, 50 },
        { 17, 115, 0, -144, 0, 7, 0, 0, 0, 0, 32, 160, 128, 50 },
        { 20, 115, 0, -144, 0, 7, 0, 0, 0, 0, 32, 160, 128, 50 }
    };
    s32 distance;
    s32 camera, i, part, other, head, z, flash;
    s32 angle;
    s16 *work;

    if (objects[number].flags > 0) {
        if (!no_disc) {
            if (!objects[number].work[0]) {
                second_battle = 1;
                if (section_load_later(7))
                    return;
                objects[number].work[0] = 1;
                return;
            }
            if (section_loading)
                return;
            if (sound_map_change[0] < 0)
                return;
            switch (objects[number].work[0]) {
            case 1:
                sound_change_map_start(8, 0);
                objects[number].work[0]++;
                return;
            case 2:
                if (section_load_later(8))
                    return;
                objects[number].work[0]++;
                return;
            case 3:
                sound_change_map_end();
                music_play_after(0);
            }
        }
        objects[number].flags |= 0x8000;
        for (part = 0; part < 16; part++)
            targets[part].on = 0;
        objects[number].position.x = (objects[number].position.x - 0x1000000 & 0x3E000000) + 0x1000000;
        objects[number].position.z = (objects[number].position.z + 0x1000000 & 0x3E000000) + 0x1000000;
        objects[number].position.y = -0xC000000;
        objects[number].offset.z = 0x120000;
        objects[number].work[26] = 16;
        part = number;
        for (i = 0; i < 30; i++) {
            objects[part].flags |= 64;
            if (i == 3)
                objects[part].flags |= 352;
            objects[part].parent = parts[i].parent;
            objects[part].model = parts[i].model;
            if (i) {
                objects[part].position.x = parts[i].x << 16;
                objects[part].position.y = parts[i].y << 16;
                objects[part].position.z = parts[i].z << 16;
                objects[part].angle.x = parts[i].angle_x;
                objects[part].angle.y = parts[i].angle_y;
                objects[part].angle.z = parts[i].angle_z;
                objects[part].argument = i;
            }
            objects[part].turn_order = parts[i].turn_order;
            other = objects[number].after;
            if (i < 22) {
                work = &objects[number].work[i];
            } else {
                work = &objects[other].work[i - 22];
            }
            *work = part;
            head = parts[i].shape;
            if (head >= 0) {
                objects[part].shape = head;
                objects[part].hit_by |= 0x8080;
                objects[part].life = parts[i].life;
                objects[part].points = parts[i].points;
            }
            objects[part].radius = parts[i].radius;
            objects[part].height = parts[i].height;
            part = objects[part].after;
        }
        part = objects[number].work[10];
        objects[part].work[0] = objects[part].position.y >> 16;
        objects[part].work[1] = objects[part].position.z >> 16;
        objects[part].speed.y = objects[part].position.y;
        objects[part].position.z -= 0x400000;
        objects[part].offset.x = 0x200000;
        part = objects[number].work[13];
        objects[part].work[0] = objects[part].position.y >> 16;
        objects[part].work[1] = objects[part].position.z >> 16;
        objects[part].speed.y = objects[part].position.y;
        objects[part].position.z -= 0x400000;
        objects[part].offset.x = 0x200000;
        part = objects[number].work[16];
        objects[part].work[0] = objects[part].position.y >> 16;
        objects[part].work[1] = objects[part].position.z >> 16;
        objects[part].speed.y = objects[part].position.y;
        objects[part].position.z += 0x400000;
        objects[part].offset.x = 0x200000;
        part = objects[number].work[19];
        objects[part].work[0] = objects[part].position.y >> 16;
        objects[part].work[1] = objects[part].position.z >> 16;
        objects[part].speed.y = objects[part].position.y;
        objects[part].position.z += 0x400000;
        objects[part].offset.x = 0x100000;
        part = objects[number].work[12];
        objects[part].work[2] = -0x1C00;
        part = objects[number].work[15];
        objects[part].work[2] = -0x1400;
        part = objects[number].work[18];
        objects[part].work[2] = -0x1C00;
        part = objects[number].work[21];
        objects[part].work[2] = -0x1400;
        part = objects[other].work[0];
        objects[part].matrix_flags |= 128;
        objects[part].work[0] = 0;
        objects[part].work[1] = 0;
        part = objects[other].work[1];
        objects[part].matrix_flags |= 128;
        objects[part].work[0] = 1;
        objects[part].work[1] = 0;
        part = objects[other].work[2];
        objects[part].matrix_flags |= 128;
        objects[part].work[0] = 2;
        objects[part].work[1] = 0;
        part = objects[other].work[3];
        objects[part].matrix_flags |= 128;
        objects[part].work[0] = 3;
        objects[part].work[1] = 0;
        part = objects[other].work[4];
        objects[part].matrix_flags |= 128;
        objects[part].work[0] = 4;
        objects[part].work[1] = 0;
        part = objects[other].work[5];
        objects[part].matrix_flags |= 128;
        objects[part].work[0] = 5;
        objects[part].work[1] = 0;
        part = objects[other].work[6];
        objects[part].matrix_flags |= 128;
        objects[part].work[0] = 6;
        objects[part].work[1] = 0;
        part = objects[other].work[7];
        objects[part].matrix_flags |= 128;
        objects[part].work[0] = 7;
        objects[part].work[1] = 0;
        part = objects[number].work[9];
        objects[part].work[0] = objects[part].work[1] = 0;
        objects[part].offset.z = -0x300000;
        objects[number].speed.y = 0x200000;
        objects[number].step = 6;
        object_destroyed[2] = -1;
        object_destroyed[4] = 0;
        stop_stage_fades();
        start_color_fade(1, 3328, 0x1400, 256, 0, 0);
        start_color_fade(4, 3373, 0x142D, 1, 0, 8);
        start_color_fade(4, 3374, 0x142E, 1, 0, 4);
        object_destroyed[16] = 1;
        return;
    }
    if (object_destroyed[0] && objects[number].step < 2) {
        camera = 2;
        if (object_destroyed[0] == 127) {
            cameras[camera].position.x = objects[number].position.x + 0x1600000;
            cameras[camera].position.z = objects[number].position.z - 0x4000000;
            cameras[camera].position.y = -0x100000;
            if (player.position.x > objects[number].position.x)
                cameras[camera].position.x -= 0x2C00000;
        }
        distance = 0x60000;
        if (object_destroyed[0] < 32) {
            distance = (object_destroyed[0] - 16) * 0x6000;
            if (object_destroyed[0] < 16)
                distance = 0;
        }
        cameras[camera].position.z += distance;
        angles_between(&cameras[camera].position, &objects[number].position, &cameras[camera].pitch + 1);
        if (object_destroyed[0] > 31) {
            if (objects[number].age & 1)
                object_destroyed[0]--;
        } else {
            object_destroyed[0]--;
            if (!object_destroyed[0])
                camera_wanted = 0;
        }
    }
    switch (objects[number].step) {
    case 0:
        if (boss1_leap_step)
            break;
        if (!(objects[number].unknown_7A & 127)) {
            i = boss_side_of_player(&objects[number].position, objects[number].angle.y, &distance);
            part = boss1_check_sides(&objects[number].position, objects[number].angle.y);
            if (distance > 768 && (i | part) != 3) {
                objects[number].work[31] = i & 1 ? 256 : -256;
                objects[number].work[30] = 1;
            } else if (boss1_check_ahead(&objects[number].position, objects[number].angle.y)) {
                if ((i | part) != 3)
                    part = i;
                objects[number].work[31] = part & 1 ? 256 : -256;
                objects[number].work[30] = 1;
            } else if (!(slRandom() & 0x700) && part != 3) {
                if (!part)
                    part = (s16)((slRandom() & 0x3000) >> 12);
                objects[number].work[31] = part & 1 ? 256 : -256;
                objects[number].work[30] = 1;
            }
            if (!object_destroyed[0] && slRandom() < 0x4000 && objects[number].work[9] < 0)
                object_destroyed[4] = 1;
        } else if (!(objects[number].unknown_7A & 31)) {
            if (objects[number].work[30])
                objects[number].work[30]--;
            if (objects[number].work[31]) {
                objects[number].unknown_7A = 0;
                objects[number].step = 1;
                objects[number].work[30] = 1;
                break;
            }
        }
        if (objects[number].work[30]) {
            part = 0;
            i = objects[number].unknown_7A & 31;
        } else {
            part = 64;
            i = objects[number].unknown_7A & 63;
        }
        if (objects[number].unknown_7A & part)
            distance = objects[number].speed.z;
        else
            distance = -objects[number].speed.z;
        other = -distance;
        part = objects[number].work[10];
        boss1_walk_leg(distance, part, i, objects[number].work[30]);
        part = objects[number].work[13];
        boss1_walk_leg(other, part, i, objects[number].work[30]);
        part = objects[number].work[16];
        boss1_walk_leg(other, part, i, objects[number].work[30]);
        part = objects[number].work[19];
        boss1_walk_leg(distance, part, i, objects[number].work[30]);
        angles_to_vector(objects[number].angle.y + 0x4000, 0, objects[number].speed.z, &place);
        objects[number].position.x += place.x;
        objects[number].position.z += place.z;
        objects[number].unknown_7A++;
        if (!(objects[number].age & 31) & !object_destroyed[0] && player.form && !object_destroyed[4] && slRandom() < 0x4000 && !objects[number].work[25])
            objects[number].work[25] = -1;
        if (boss1_leap_step) {
            objects[number].step = 5;
            objects[number].speed.y = 0x180000;
        }
        break;
    case 1:
        objects[number].angle.y += objects[number].work[31];
        if (objects[number].unknown_7A & 32)
            distance = objects[number].speed.z;
        else
            distance = -objects[number].speed.z;
        other = -distance;
        i = objects[number].unknown_7A & 31;
        part = objects[number].work[10];
        boss1_walk_leg(distance, part, i, objects[number].work[30]);
        part = objects[number].work[13];
        boss1_walk_leg(other, part, i, objects[number].work[30]);
        part = objects[number].work[16];
        boss1_walk_leg(other, part, i, objects[number].work[30]);
        part = objects[number].work[19];
        boss1_walk_leg(distance, part, i, objects[number].work[30]);
        if (++objects[number].unknown_7A == 64) {
            objects[number].step = 0;
            objects[number].unknown_7A = 32;
            objects[number].work[30] = 2;
            objects[number].work[31] = 0;
            if (!object_destroyed[0] && slRandom() < 0x6000 && objects[number].work[9] < 0) {
                object_destroyed[4] = 1;
                objects[number].step = 5;
                objects[number].speed.y = 0x180000;
            }
        }
        break;
    case 4:
        if (objects[number].age < 32)
            break;
        switch (objects[number].unknown_7A) {
        case 0:
            if (objects[number].position.y < -0x320000)
                objects[number].position.y += 0x20000;
            if (objects[number].age > 160) {
                objects[number].unknown_7A++;
                start_color_offset_fade(0, 16, 8, &colors[1], &colors[2]);
                start_color_offset_fade(1, 64, 8, &colors[1], &colors[0]);
                objects[number].work[27] = 0;
            }
            part = objects[number].work[10];
            boss1_hang_leg(number, part);
            part = objects[number].work[13];
            boss1_hang_leg(number, part);
            part = objects[number].work[16];
            boss1_hang_leg(number, part);
            part = objects[number].work[19];
            boss1_hang_leg(number, part);
            cameras[2].position.y += 0x10000;
            break;
        case 1:
            objects[number].work[27] += 8;
            if (objects[number].work[27] >= 240) {
                part = number;
                do {
                    objects[part].hidden = 1;
                    part = objects[part].after;
                } while (part >= 0);
                objects[number].unknown_7A++;
                start_color_offset_fade(0, 16, 8, &colors[2], &colors[1]);
                start_color_offset_fade(1, 64, 8, &colors[0], &colors[1]);
                part = boss1_flash;
                if (part >= 0) {
                    free_object_parts(part);
                    boss1_flash = -1;
                }
            }
            break;
        case 2:
            objects[number].work[27] -= 8;
            if (objects[number].work[27] <= 0)
                objects[number].unknown_7A++;
            break;
        default:
            camera_wanted = 0;
            free_object_parts(number);
            if (!debug_on)
                stage_over = 1;
            return;
        }
        if (!objects[number].hidden) {
            for (i = 0; i < 4; i++) {
                distance = slMulFX(slRandom() - 0x8000, 0x800000);
                z = slMulFX(slRandom() - 0x8000, 0x2800000);
                angle = objects[number].angle.y;
                place.x = slMulFX(slCos((s16)angle), distance) - slMulFX(slSin((s16)angle), z);
                place.z = slMulFX(slSin((s16)angle), distance) + slMulFX(slCos((s16)angle), z);
                place.x += objects[number].position.x;
                place.y = objects[number].position.y + 0x280000;
                place.z += objects[number].position.z;
                part = i & 1 ? 0x3001 : 1;
                part = new_object(15, &place, part, 0);
                if (part >= 0) {
                    objects[part].work[0] = slRandom();
                    objects[part].work[1] = 0x4000 - ((u16)slRandom() >> 4);
                    objects[part].work[2] = 12;
                }
            }
        }
        cameras[2].yaw -= 128;
        cameras[2].roll -= 40;
        if (cameras[2].distance > 0x1000000)
            cameras[2].distance -= 0x20000;
        part = boss1_flash;
        if (part >= 0)
            objects[part].position.y = objects[number].position.y;
        break;
    case 5:
        objects[number].position.y += objects[number].speed.y;
        place.x = objects[number].position.x;
        place.y = objects[number].position.y;
        place.z = objects[number].position.z;
        switch (boss1_leap_step) {
        case 1:
            objects[number].speed.y = -0x800000 - objects[number].position.y >> 4;
            if (objects[number].speed.y < 0x10000) {
                objects[number].speed.y = -0x400000;
                new_object(66, &objects[number].position, 0, 0);
                boss1_leap_step++;
            }
            break;
        case 2:
            if (objects[number].position.y < -0x800000)
                objects[number].speed.y += 0x20000;
            if (objects[number].position.y < -0x4100000) {
                objects[number].speed.y = 0;
                object_destroyed[4]++;
                object_destroyed[5] = 0;
            }
            break;
        case 3:
            if ((u8)++object_destroyed[5] > 80) {
                objects[number].speed.y = 0x10000;
                object_destroyed[4]++;
            }
            break;
        case 4:
            if (objects[number].speed.y < 0x200000)
                objects[number].speed.y += 0x10000;
            if (objects[number].position.y >= -0x1000000)
                boss1_leap_step++;
            break;
        case 5:
            place.y = (place.y + 0x1000000 >> 2) - 0x1000000;
            objects[number].speed.y = -0x800000 - objects[number].position.y >> 3;
            if (objects[number].speed.y < 0x10000)
                boss1_leap_step++;
            break;
        case 6:
            place.y = (place.y + 0x1000000 >> 2) - 0x1000000;
            objects[number].speed.y = -0x1340000 - objects[number].position.y >> 4;
            if (objects[number].speed.y < -0x80000)
                objects[number].speed.y = -0x80000;
            if (objects[number].position.y < -0x12C0000) {
                objects[number].position.y = -0x12C0000;
                objects[number].speed.y = 0;
                objects[number].step = 0;
                boss1_leap_step = 0;
            }
            break;
        }
        if (objects[number].speed.y) {
            part = objects[number].work[10];
            boss1_hang_leg(number, part);
            part = objects[number].work[13];
            boss1_hang_leg(number, part);
            part = objects[number].work[16];
            boss1_hang_leg(number, part);
            part = objects[number].work[19];
            boss1_hang_leg(number, part);
        }
        break;
    case 6:
        camera = 2;
        camera_wanted = camera;
        if (!objects[number].unknown_7A) {
            cameras[camera].height = cameras[camera].distance = 0;
            cameras[camera].pitch = 0;
            cameras[camera].yaw = slRandom() & 0xFF00;
            cameras[camera].roll = 0;
            cameras[camera].position.y = -0x1C00000;
            object_destroyed[0] = 127;
            objects[number].unknown_7A++;
        }
        cameras[camera].yaw += 256;
        cameras[camera].position.x = objects[number].position.x + slCos((s16)(cameras[camera].yaw - 0x8000)) * 640;
        cameras[camera].position.z = objects[number].position.z + slSin((s16)(cameras[camera].yaw - 0x8000)) * 640;
        objects[number].position.y += objects[number].speed.y;
        place.x = objects[number].position.x;
        place.y = objects[number].position.y;
        place.z = objects[number].position.z;
        switch (objects[number].unknown_7A) {
        case 1:
            angles_between(&cameras[camera].position, &place, angles);
            cameras[camera].roll = angles[1];
            if (objects[number].position.y >= -0x1000000)
                objects[number].unknown_7A++;
            break;
        case 2:
            place.y = (place.y + 0x1000000 >> 2) - 0x1000000;
            angles_between(&cameras[camera].position, &place, angles);
            cameras[camera].roll = angles[1];
            objects[number].speed.y = -0x800000 - objects[number].position.y >> 3;
            if (objects[number].speed.y < 0x10000)
                objects[number].unknown_7A++;
            break;
        case 3:
            place.y = (place.y + 0x1000000 >> 2) - 0x1000000;
            angles_between(&cameras[camera].position, &place, angles);
            cameras[camera].roll = angles[1];
            objects[number].speed.y = -0x1340000 - objects[number].position.y >> 4;
            if (objects[number].speed.y < -0x80000)
                objects[number].speed.y = -0x80000;
            if (objects[number].position.y < -0x12C0000) {
                objects[number].position.y = -0x12C0000;
                objects[number].speed.y = 0;
                objects[number].age = 0;
                objects[number].step = 0;
                objects[number].speed.z = -0x40000;
                objects[number].unknown_7A = 32;
                objects[number].work[30] = 2;
            }
            break;
        case 4:
            if (objects[number].age > 63) {
                objects[number].age = 0;
                objects[number].step = 0;
                objects[number].speed.z = -0x40000;
                objects[number].unknown_7A = 32;
                objects[number].work[30] = 2;
                camera_wanted = 0;
            }
            break;
        }
        if (objects[number].speed.y) {
            part = objects[number].work[10];
            boss1_hang_leg(number, part);
            part = objects[number].work[13];
            boss1_hang_leg(number, part);
            part = objects[number].work[16];
            boss1_hang_leg(number, part);
            part = objects[number].work[19];
            boss1_hang_leg(number, part);
        }
        break;
    }
    slPushMatrix();
    head = objects[number].after;
    part = objects[head].work[0];
    objects[head].work[0] = boss1_turret(part);
    part = objects[head].work[1];
    objects[head].work[1] = boss1_turret(part);
    part = objects[head].work[2];
    objects[head].work[2] = boss1_turret(part);
    part = objects[head].work[3];
    objects[head].work[3] = boss1_turret(part);
    part = objects[head].work[4];
    objects[head].work[4] = boss1_turret(part);
    part = objects[head].work[5];
    objects[head].work[5] = boss1_turret(part);
    part = objects[head].work[6];
    objects[head].work[6] = boss1_turret(part);
    part = objects[head].work[7];
    objects[head].work[7] = boss1_turret(part);
    part = objects[number].work[9];
    boss1_belly_gun(part);
    i = objects[number].work[25];
    if (i) {
        if (i < 0) {
            objects[number].work[25] = 48;
            i = 48;
        }
        if (!(i & 7)) {
            i >>= 3;
            part = objects[number].work[7];
            if (part >= 0)
                boss1_launch_missile(part, i);
            part = objects[number].work[8];
            if (part >= 0)
                boss1_launch_missile(part, i);
        }
        objects[number].work[25]--;
    }
    slPopMatrix();
    part = objects[number].work[3];
    objects[number].work[3] = boss1_break_part(part);
    if (part < 0) {
        part = objects[number].work[4];
        if (part >= 0)
            objects[part].life = 0;
    }
    part = objects[number].work[4];
    objects[number].work[4] = boss1_break_part(part);
    part = objects[number].work[5];
    objects[number].work[5] = boss1_break_part(part);
    part = objects[number].work[6];
    objects[number].work[6] = boss1_break_part(part);
    part = objects[number].work[7];
    objects[number].work[7] = boss1_break_part(part);
    part = objects[number].work[8];
    objects[number].work[8] = boss1_break_part(part);
    part = objects[number].work[9];
    objects[number].work[9] = boss1_break_part(part);
    if (object_destroyed[0] != 127) {
        part = objects[number].work[3];
        if (part >= 0) {
            objects[part].angle.y += 256;
            if (objects[part].life < 512 && object_destroyed[16]) {
                say_line(3, 1);
                object_destroyed[16] = 0;
            }
        }
    }
    if (objects[number].work[26]) {
        draw_boss1_gauge(objects[number].work[3], 2048);
        targets[0].on = -1;
        targets[0].number = 8;
        targets[0].x = objects[number].position.x;
        targets[0].unknown_08 = objects[number].position.y;
        targets[0].z = objects[number].position.z;
        boss1_unused = 0;
        i = 0;
        if (objects[number].work[3] < 0)
            i = 1;
        else if (objects[number].work[26] < 2) {
            i = 1;
            player.points += 5000;
        }
        if (i) {
            part = number;
            do {
                objects[part].hit_by &= 0x7F7F;
                objects[part].life = 0;
                part = objects[part].after;
            } while (part >= 0);
            objects[number].step = 4;
            objects[number].age = objects[number].unknown_7A = 0;
            objects[number].work[26] = 0;
            clear_shots();
            draw_boss1_gauge(number, -1);
            targets[0].on = 0;
            camera_wanted = 2;
            cameras[2].position.x = objects[number].position.x;
            cameras[2].position.y = objects[number].position.y;
            cameras[2].position.z = objects[number].position.z;
            cameras[2].distance = 0x3000000;
            cameras[2].height = 0;
            cameras[3].position.x = 0;
            cameras[2].yaw = -0x1000;
            cameras[2].yaw = slRandom();
            cameras[2].roll = 512;
            flash = new_object(7, &objects[number].position, 0, 0);
            boss1_flash = flash;
        }
    }
}




