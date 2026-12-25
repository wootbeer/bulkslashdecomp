/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Camera cameras[];
extern Object objects[];
extern Player player;
extern u16 camera_wanted, no_new_objects;
extern s16 frame_count, navigator;
extern s8 object_destroyed[];
extern s32 abs(), new_shots_fan(), get_angles_to_player(), new_object(), new_shot(), rotate_matrix(), slCalcPoint(), slMulFX(), slPopMatrix(), slPushUnitMatrix(), slRandom(), slSin();
extern s32 start_color_fade(), start_color_offset_fade(), step_by_4(), turn_angle(), clear_gauge(), remove_object_part(), scatter_object(), explode_object();
extern s32 voice_close(), load_faces(), start_navigator(), music_play_after();
extern void slLoadTranslate(), slTranslate();
void last_boss_act(s8 object)
{
    Vector colors[3] = { { -255, -255, -255 }, { 0, 0, 0 }, { 255, 255, 255 } };
    Vector place;
    ANGLE angles[2];
    s16 attacks[16] = { 4, 5, 5, 3, 6, 5, 5, 6, 4, 5, 3, 6, 6, 5, 5, 4 };
    Gauge gauge;
    s16 part, i;

    switch (objects[object].step) {
    case 0:
        if (!objects[object].work[0]) {
            if (abs(objects[object].position.x - player.position.x) < 0x1800000 && abs(objects[object].position.z - player.position.z) < 0x1800000) {
                part = new_object(6, &objects[object].position, 0, 1);
                if (part >= 0)
                    objects[part].work[31] = object;
                objects[object].work[0]++;
            } else {
                get_angles_to_player(&objects[object].position, angles);
                objects[object].angle.y = angles[0];
            }
        } else if (!object_destroyed[240]) {
            place.x = place.y = place.z = 0;
            new_object(72, &place, object, 1);
            objects[object].step = 1;
            music_play_after(0);
            part = object;
            while (part >= 0) {
                if (objects[part].life)
                    objects[part].hit_by |= -0x7F80;
                part = objects[part].after;
            }
        }
        break;
    case 1:
        if (!objects[object].work[8]) {
            if (objects[object].work[9]) {
                objects[object].work[9]--;
                if (!objects[object].work[9]) {
                    objects[object].step = 2;
                    objects[object].work[0] = 0;
                }
            } else
                objects[object].work[9] = (slRandom() & 31) + 32;
            if (!(objects[object].age & 31)) {
                objects[object].work[5] = 8;
                objects[object].work[10] ^= 1;
            }
        } else {
            if (objects[object].work[9]) {
                objects[object].work[9]--;
                if (!objects[object].work[9]) {
                    objects[object].step = attacks[objects[object].work[10]];
                    objects[object].work[0] = 0;
                    objects[object].work[10] = (objects[object].work[10] + 1) & 15;
                }
            } else
                objects[object].work[9] = (slRandom() & 31) + 32;
            if (!(objects[object].age & 63))
                objects[object].work[5] = 6;
        }
        break;
    case 2:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            objects[object].work[1] = 2;
            break;
        case 1:
            if (!(objects[object].age & 15)) {
                slPushUnitMatrix();
                slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                rotate_matrix(objects[object].turn_order, &objects[object].angle);
                slCalcPoint(0, 0, 0x400000, &place);
                part = new_object(73, &place, 0, 1);
                if (part >= 0)
                    objects[part].angle.y = objects[object].angle.y + 0x2000;
                part = new_object(73, &place, 0, 1);
                if (part >= 0)
                    objects[part].angle.y = objects[object].angle.y + 0x6000;
                slCalcPoint(0, 0, -0x400000, &place);
                part = new_object(73, &place, 0, 1);
                if (part >= 0)
                    objects[part].angle.y = objects[object].angle.y - 0x6000;
                part = new_object(73, &place, 0, 1);
                if (part >= 0)
                    objects[part].angle.y = objects[object].angle.y - 0x2000;
                slPopMatrix();
                if (!--objects[object].work[1]) {
                    objects[object].work[0]++;
                    objects[object].work[1] = 32;
                }
            }
            break;
        case 2:
            if (!--objects[object].work[1])
                objects[object].step = 1;
            break;
        }
        break;
    case 3:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            objects[object].work[1] = 32;
            objects[object].work[6] = 1;
            slPushUnitMatrix();
            slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
            rotate_matrix(objects[object].turn_order, &objects[object].angle);
            slCalcPoint(0x3C0000, 0x3C0000, 0x3C0000, &place);
            part = new_object(75, &place, 0, 1);
            if (part >= 0) {
                objects[part].angle.x = objects[object].angle.x;
                objects[part].angle.y = objects[object].angle.y;
                objects[part].angle.z = objects[object].angle.z;
                objects[part].work[31] = object;
            }
            slCalcPoint(0x3C0000, 0x3C0000, -0x3C0000, &place);
            part = new_object(75, &place, 1, 1);
            if (part >= 0) {
                objects[part].angle.x = objects[object].angle.x;
                objects[part].angle.y = objects[object].angle.y;
                objects[part].angle.z = objects[object].angle.z;
                objects[part].work[31] = object;
            }
            slPopMatrix();
            objects[object].work[30] = 1;
            break;
        case 1:
            objects[object].work[1]--;
            if (!objects[object].work[1]) {
                objects[object].work[0] = 2;
                objects[object].work[1] = 128;
                objects[object].work[2] = 16;
                objects[object].work[4] = 1;
            }
            break;
        case 2:
            get_angles_to_player(&objects[object].position, angles);
            objects[object].angle.y = turn_angle(objects[object].angle.y, angles[0], 2048);
            if (objects[object].work[2] && !(objects[object].age & 3)) {
                slPushUnitMatrix();
                slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                rotate_matrix(objects[object].turn_order, &objects[object].angle);
                slCalcPoint(0xC00000, 0x180000, 0, &place);
                new_shots_fan(30, &place, 28, objects[object].angle.y, objects[object].angle.z, 3);
                objects[object].work[2]--;
                slPopMatrix();
            }
            if (!--objects[object].work[1]) {
                objects[object].step = 1;
                objects[object].work[4] = 0;
                objects[object].work[6] = 0;
            }
            break;
        }
        break;
    case 4:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            objects[object].work[1] = 32;
            objects[object].work[4] = 1;
            objects[object].work[6] = 1;
            objects[object].work[20] = 1;
            objects[object].work[11] = 0;
            break;
        case 1:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 32;
                objects[object].work[24] = 3;
                objects[object].work[12] = (slMulFX(0x1000000, slRandom()) + player.position.x - 0x800000) >> 16;
                objects[object].work[13] = (slMulFX(0x1000000, slRandom()) + player.position.y - 0x800000) >> 16;
                objects[object].work[14] = (slMulFX(0x1000000, slRandom()) + player.position.z - 0x800000) >> 16;
                objects[object].work[15] = (slMulFX(0x1000000, slRandom()) + player.position.x - 0x800000) >> 16;
                objects[object].work[16] = (slMulFX(0x1000000, slRandom()) + player.position.y - 0x800000) >> 16;
                objects[object].work[17] = (slMulFX(0x1000000, slRandom()) + player.position.z - 0x800000) >> 16;
            }
            break;
        case 2:
            if (frame_count & 1)
                objects[object].work[11]++;
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 144;
                objects[object].work[11] = -1;
                place.x = place.y = place.z = 0;
                part = new_object(76, &place, 0, 1);
                if (part >= 0) {
                    objects[part].matrix_flags |= 1;
                    objects[part].parent = objects[object].work[18];
                }
                part = new_object(76, &place, 0, 1);
                if (part >= 0) {
                    objects[part].matrix_flags |= 1;
                    objects[part].parent = objects[object].work[19];
                }
            }
            break;
        case 3:
            if (!--objects[object].work[1]) {
                objects[object].work[4] = 0;
                objects[object].work[6] = 0;
                objects[object].work[20] = 2;
                objects[object].step = 1;
                objects[object].work[24] = 2;
            }
            objects[object].work[12] = step_by_4(objects[object].work[12], player.position.x >> 16);
            objects[object].work[13] = step_by_4(objects[object].work[13], player.position.y >> 16);
            objects[object].work[14] = step_by_4(objects[object].work[14], player.position.z >> 16);
            objects[object].work[15] = step_by_4(objects[object].work[15], player.position.x >> 16);
            objects[object].work[16] = step_by_4(objects[object].work[16], player.position.y >> 16);
            objects[object].work[17] = step_by_4(objects[object].work[17], player.position.z >> 16);
            break;
        }
        break;
    case 5:
        if (!objects[object].work[0]) {
            objects[object].work[0]++;
            objects[object].work[1] = 32;
            for (i = 0; i < 4; i++) {
                part = new_object(74, &objects[object].position, 0, 1);
                if (part >= 0)
                    objects[part].angle.y = objects[object].angle.y + (i << 14) + 0x2000;
            }
        } else if (!--objects[object].work[1])
            objects[object].step = 1;
        break;
    case 6:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            objects[object].work[1] = 32;
            objects[object].work[2] = 0;
            objects[object].work[3] = slRandom() < 0x8000;
            objects[object].work[4] = 1;
            objects[object].work[6] = 1;
            break;
        case 1:
            if (objects[object].work[2] < 0x1800) {
                objects[object].work[2] += 256;
                if (objects[object].work[2] > 0x1800)
                    objects[object].work[2] = 0x1800;
            }
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 64;
            }
            break;
        case 2:
            if (objects[object].work[1]) {
                slPushUnitMatrix();
                slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                rotate_matrix(objects[object].turn_order, &objects[object].angle);
                slCalcPoint(0xC00000, 0x180000, 0, &place);
                new_shot(30, &place, 32, objects[object].angle.y, objects[object].angle.z + (slMulFX(slSin((ANGLE)(objects[object].work[1] * 0x1000)), 0x10000000) >> 16));
                new_shot(30, &place, 32, objects[object].angle.y, objects[object].angle.z - (slMulFX(slSin((ANGLE)(objects[object].work[1] * 0x1000)), 0x10000000) >> 16));
                if (!--objects[object].work[1]) {
                    objects[object].work[0]++;
                    objects[object].work[1] = 32;
                }
                slPopMatrix();
            }
            break;
        default:
            if (objects[object].work[2] > 0) {
                objects[object].work[2] -= 512;
                if (objects[object].work[2] < 0)
                    objects[object].work[2] = 0;
            }
            if (!--objects[object].work[1]) {
                objects[object].step = 1;
                objects[object].work[4] = 0;
                objects[object].work[6] = 0;
            }
            break;
        }
        if (objects[object].work[0]) {
            if (objects[object].work[3])
                objects[object].angle.y -= objects[object].work[2];
            else
                objects[object].angle.y += objects[object].work[2];
        }
        break;
    case -1:
        switch (objects[object].work[0]) {
        case 0:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 64;
                camera_wanted = 2;
                cameras[2].position.x = objects[object].position.x;
                cameras[2].position.y = objects[object].position.y;
                cameras[2].position.z = objects[object].position.z;
                cameras[2].distance = 0x3000000;
                cameras[2].height = 0;
                cameras[3].position.x = 0;
                cameras[2].yaw = objects[object].angle.y - 0x8000;
                cameras[2].roll = 2048;
            } else if (objects[object].work[1] > 16 && !(objects[object].age & 3)) {
                part = new_object(15, &objects[object].matrix.place, (slRandom() & 0x3000) | 6, 1);
                if (part >= 0) {
                    objects[part].work[3] = 64;
                    objects[part].work[4] = 64;
                    objects[part].work[5] = 64;
                    objects[part].work[11] = 64;
                    objects[part].work[12] = 64;
                    objects[part].work[13] = 64;
                }
            }
            break;
        case 1:
            if (objects[object].work[1] < 32) {
                objects[object].position.x = objects[object].speed.x + slMulFX(slRandom(), 0x40000);
                objects[object].position.z = objects[object].speed.z + slMulFX(slRandom(), 0x40000);
            }
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 32;
            }
            break;
        case 2:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 128;
                objects[object].work[24] = 1;
            }
            if (cameras[2].distance > 0x2000000)
                cameras[2].distance -= 0x100000;
            objects[object].position.x = objects[object].speed.x + slMulFX(slRandom(), 0x40000);
            objects[object].position.z = objects[object].speed.z + slMulFX(slRandom(), 0x40000);
            break;
        case 3:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 32;
                objects[object].work[2] = 0;
                objects[object].work[22] = 1;
                objects[object].work[20] = 2;
                cameras[2].distance = 0x3000000;
                cameras[2].height = 0;
                cameras[2].yaw = objects[object].angle.y;
                cameras[2].roll = -2048;
            } else {
                cameras[2].yaw += 512;
                cameras[2].roll -= 32;
                if (cameras[2].distance > 0x1400000)
                    cameras[2].distance -= 0x80000;
                if (cameras[2].height < 0x800000)
                    cameras[2].height += 0x10000;
                if (objects[object].work[1] == 32) {
                    start_color_fade(3, 0x14DE, 0x14DE, 1, 0x801F, 16);
                    objects[object].work[20] = 1;
                }
            }
            break;
        case 4:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 64;
                objects[object].work[22]++;
            }
            if (objects[object].work[1] < 8 && cameras[2].distance > 0x1000000)
                cameras[2].distance -= 0x80000;
            break;
        case 5:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 48;
            }
            if (objects[object].work[1] <= 32) {
                cameras[2].yaw += 1024;
                cameras[2].distance += 0x40000;
                cameras[2].roll += 128;
            } else if (cameras[2].distance > 0x1000000)
                cameras[2].distance -= 0x80000;
            break;
        default:
            if (!--objects[object].work[1]) {
                camera_wanted = 0;
                objects[object].step = 1;
                objects[object].hit_by |= -0x7F80;
                objects[object].speed.x = objects[object].speed.y = objects[object].speed.z = 0;
                objects[object].work[9] = 16;
                objects[object].work[10] = 0;
            }
            break;
        }
        break;
    default:
        switch (objects[object].work[0]) {
        case 0:
            if (object_destroyed[240])
                return;
            objects[object].work[0]++;
            new_object(7, &objects[object].position, 0, 1);
            camera_wanted = 2;
            cameras[2].position.x = objects[object].position.x;
            cameras[2].position.y = objects[object].position.y;
            cameras[2].position.z = objects[object].position.z;
            cameras[2].distance = 0x2800000;
            cameras[2].height = 0;
            cameras[3].position.x = 0;
            cameras[2].yaw = -0x1000;
            cameras[2].yaw = slRandom();
            cameras[2].roll = 512;
            break;
        case 1:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 32;
            }
        case 2:
            objects[object].work[1]--;
            if (!objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 24;
            }
            break;
        case 3:
            if (!(objects[object].age & 3)) {
                part = remove_object_part(object, objects[object].work[1]);
                objects[part].turn_order = 0;
                scatter_object(part);
                objects[object].work[1]--;
                if (!objects[object].work[1]) {
                    objects[object].work[0]++;
                    objects[object].work[1] = 48;
                    start_color_offset_fade(0, 16, 8, &colors[1], &colors[2]);
                    start_color_offset_fade(1, 64, 8, &colors[1], &colors[0]);
                }
            }
            break;
        default:
            objects[object].work[1]--;
            if (!objects[object].work[1]) {
                explode_object(object);
                start_color_offset_fade(0, 16, 8, &colors[2], &colors[1]);
                start_color_offset_fade(1, 64, 8, &colors[0], &colors[1]);
                camera_wanted = 0;
                object_destroyed[0] = 0;
                gauge.column = 10;
                gauge.row = 2;
                gauge.length = 19;
                clear_gauge(gauge);
                no_new_objects = 0;
                if (!object_destroyed[241])
                    voice_close();
                load_faces(navigator);
                start_navigator();
                return;
            }
            break;
        }
        if (objects[object].work[0] == 2 || objects[object].work[0] == 3) {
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
        cameras[2].yaw -= 64;
        cameras[2].roll -= 16;
        if (cameras[2].distance > 0x1000000)
            cameras[2].distance -= 0x8000;
        break;
    }
}

