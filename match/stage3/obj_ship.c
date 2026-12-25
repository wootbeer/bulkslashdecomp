/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void draw_ship_shield(), new_ship_exhaust(), slGetTranslate(), slPrint(), slRotY();
extern s32 abs(), angles_to_vector(), free_later_parts(), free_object_parts(), new_object(), put_on_ground(), rotate_matrix(), say_line(), slMulFX(), slPopMatrix(), slPushMatrix(), slPushUnitMatrix(), slRandom(), slSin(), slTranslate(), text_locate(), turn_angle();
extern Camera cameras[4];
extern Object objects[112];
extern Player player;
extern u16 strength;
extern Target targets[16];
extern u16 camera_wanted;
extern s16 stage_over;
extern s16 message_wanted;
extern s16 no_lines;
extern s32 ship_object;
extern s16 targets_left;
void obj_ship(s8 object)
{
    Vector place;
    s16 parts[5][5] = {
        { 0, 75, 0, 0, 0 },
        { 0, 657, 0, -96, 0 },
        { 0, 79, -88, 5, -45 },
        { 0, 80, -88, 5, 45 },
        { 0, 81, 120, 4, 0 }
    };
    s32 i, part;

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8100;
        objects[object].hit_by |= 0x4000;
        put_on_ground(object);
        objects[object].position.y -= 0x3C0000;
        objects[object].shape = 0;
        objects[object].radius = 96;
        objects[object].angle.y = -0x4000;
        i = 0;
        part = object;
        do {
            objects[part].flags |= 64;
            objects[part].parent = parts[i][0];
            objects[part].model = parts[i][1];
            if (i) {
                objects[object].number = 0;
                objects[part].position.x = parts[i][2] << 16;
                objects[part].position.y = parts[i][3] << 16;
                objects[part].position.z = parts[i][4] << 16;
            }
            objects[part].turn_order = 7;
            part = objects[part].after;
            i++;
        } while (part >= 0);
        part = objects[object].after;
        objects[part].flags |= 128;
        objects[part].color = 0x39A0;
        objects[part].sprite_scale = 0x18000;
        objects[object].life = 0x1800;
        ship_object = object;
        targets[0].on = -1;
        targets[0].x = objects[object].position.x;
        targets[0].unknown_08 = objects[object].position.y;
        targets[0].z = objects[object].position.z;
        slPushUnitMatrix();
        slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
        slRotY((s16)-objects[object].angle.y);
        slPushMatrix();
        slTranslate(0, 0, -0x800000);
        slGetTranslate(&place);
        new_object(39, &place, 0, 1);
        slPopMatrix();
        slTranslate(0, 0, 0x800000);
        slGetTranslate(&place);
        new_object(39, &place, 1, 1);
        slPopMatrix();
        objects[object].work[0] = 0;
        objects[object].work[1] = 32;
        objects[object].work[8] = 3;
        objects[object].work[9] = 640;
        objects[object].work[16] = 1;
        slPrint("SHIP SHIELD", text_locate(11, 1));
        draw_ship_shield(object, 0);
        targets_left = 1;
    } else {
        part = objects[object].after;
        objects[part].position.y = slMulFX(slSin(objects[object].work[6]), 0x40000) - 0x600000;
        objects[object].work[6] += 2048;
        switch (objects[object].step) {
        case 0:
            switch (objects[object].work[0]) {
            case 0:
                objects[object].work[1]--;
                if (!objects[object].work[1]) {
                    objects[object].work[0]++;
                    objects[object].work[1] = 32;
                }
                break;
            case 1:
                part = objects[object].after;
                for (part = objects[part].after; part >= 0; part = objects[part].after)
                    objects[part].scale.y -= 2048;
                objects[object].work[1]--;
                if (!objects[object].work[1]) {
                    objects[object].work[0]++;
                    objects[object].work[1] = 128;
                    objects[object].work[2] = 0;
                    free_later_parts(object, 2);
                }
                break;
            case 2:
                if (objects[object].work[4] <= 31)
                    objects[object].work[4]++;
                if (objects[object].work[1])
                    objects[object].work[1]--;
                else {
                    if (objects[object].angle.z <= 0x1FFF)
                        objects[object].angle.z += objects[object].work[2];
                    if (objects[object].work[2] <= 511)
                        objects[object].work[2] += 8;
                }
                if (objects[object].position.y <= -0x2800000) {
                    objects[object].work[0]++;
                    objects[object].work[2] = 0;
                }
                if (!(objects[object].age & 1))
                    new_ship_exhaust(object);
                break;
            case 3:
                if (objects[object].angle.z > 0) {
                    objects[object].angle.z -= objects[object].work[2];
                    if (objects[object].work[2] <= 511)
                        objects[object].work[2] += 8;
                } else
                    objects[object].step++;
                break;
            }
            break;
        case 1:
            if (objects[object].work[4] > 16)
                objects[object].work[4]--;
            objects[object].work[9]--;
            if (!objects[object].work[9]) {
                if (!objects[object].work[8]) {
                    objects[object].step = 3;
                    objects[object].life = -1;
                    objects[object].work[0] = 0;
                } else {
                    objects[object].step++;
                    objects[object].work[0] = 64;
                }
            }
            break;
        case 2:
            objects[object].angle.y += 256;
            objects[object].work[0]--;
            if (!objects[object].work[0]) {
                objects[object].step = 1;
                objects[object].work[8]--;
                if (objects[object].work[8])
                    objects[object].work[9] = 1280;
                else {
                    objects[object].work[9] = 960;
                }
            }
            break;
        case 3:
            switch (objects[object].work[0]) {
            case 0:
                objects[object].work[0]++;
                objects[object].work[1] = 32;
                camera_wanted = 2;
                cameras[2].yaw = objects[object].angle.y - 0x6000;
                cameras[2].roll = -0x1000;
                cameras[2].distance = 0x2000000;
                cameras[2].height = 0;
                no_lines = 1;
                break;
            case 1:
                if (!--objects[object].work[1]) {
                    objects[object].work[0]++;
                    objects[object].work[1] = 48;
                }
                break;
            case 2:
                objects[object].angle.z = turn_angle(objects[object].angle.z, 0x2000, 256);
                if (!--objects[object].work[1]) {
                    objects[object].work[0]++;
                    objects[object].work[1] = 128;
                    slPrint("           ", text_locate(11, 1));
                    draw_ship_shield(object, 1);
                }
                if (!(objects[object].age & 1) && objects[object].work[1] <= 15)
                    new_ship_exhaust(object);
                break;
            case 3:
                if (objects[object].work[4] <= 255)
                    objects[object].work[4] += 4;
                cameras[2].yaw = turn_angle(cameras[2].yaw, objects[object].angle.y, 1024);
                if (cameras[2].roll <= 0x1FFF)
                    cameras[2].roll += 256;
                if (!--objects[object].work[1]) {
                    no_lines = 0;
                    message_wanted = 3;
                    camera_wanted = 0;
                    new_object(13, &objects[object].position, 0, 0);
                    targets[0].on = 0;
                    free_object_parts(object);
                    targets_left = 0;
                }
                if (!(objects[object].age & 1))
                    new_ship_exhaust(object);
                break;
            }
            if (objects[object].work[0] <= 2) {
                cameras[2].position.x = objects[object].position.x;
                cameras[2].position.y = objects[object].position.y;
                cameras[2].position.z = objects[object].position.z;
            }
            break;
        case 4:
            switch (objects[object].work[0]) {
            case 0:
                objects[object].work[0]++;
                camera_wanted = 2;
                cameras[2].position.x = objects[object].position.x;
                cameras[2].position.y = objects[object].position.y;
                cameras[2].position.z = objects[object].position.z;
                cameras[2].yaw = objects[object].angle.y + 0x6000;
                cameras[2].roll = 0x1000;
                cameras[2].distance = 0x2000000;
                cameras[2].height = 0;
                no_lines = 1;
                break;
            case 1:
                if (objects[object].angle.z > -0x2000)
                    objects[object].angle.z -= 256;
                objects[object].speed.y += 0x8000;
                slPushUnitMatrix();
                slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                rotate_matrix(objects[object].turn_order, &objects[object].angle);
                slTranslate(-0x800000, 0, 0);
                slGetTranslate(&place);
                slPopMatrix();
                new_object(15, &place, slRandom() & 0x3000, 1);
                if (objects[object].position.y > -0x3C0000) {
                    message_wanted = 4;
                    objects[object].work[0]++;
                    objects[object].work[1] = 64;
                    for (part = object; part >= 0; part = objects[part].after)
                        objects[part].hidden = -1;
                    camera_wanted = 0;
                    ship_object = -1;
                    no_lines = 0;
                    say_line(13, 0);
                }
                objects[object].position.x += objects[object].speed.x;
                objects[object].position.y += objects[object].speed.y;
                objects[object].position.z += objects[object].speed.z;
                cameras[2].distance += 0x80000;
                if (cameras[2].roll > -0x4000)
                    cameras[2].roll -= 512;
                break;
            case 2:
                if (!--objects[object].work[1])
                    stage_over = -1;
                break;
            }
            return;
        }
        angles_to_vector(objects[object].angle.y, objects[object].angle.z, objects[object].work[4] * 0x4000, &objects[object].speed);
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        if (!(objects[object].age & 15)) {
            targets[0].x = objects[object].position.x;
            targets[0].unknown_08 = objects[object].position.y;
            targets[0].z = objects[object].position.z;
        }
        if ((abs(objects[object].position.x - player.position.x) > 0x6000000 || abs(objects[object].position.z - player.position.z) > 0x6000000) && !(objects[object].age & 15) && slRandom() < (strength >> 3) + 0x6000 && objects[object].life >= 0) {
            objects[object].life -= slRandom() & 192;
            if (objects[object].life < 0)
                objects[object].life = 0;
        }
        if (objects[object].life <= 4095) {
            objects[object].work[16]--;
            if (!objects[object].work[16]) {
                if (slRandom() & 3) {
                    part = new_object(15, &objects[object].position, 0x3007, 1);
                    if (part >= 0) {
                        objects[part].work[0] = slRandom();
                        objects[part].work[1] = 0x3000;
                        objects[part].work[2] = 8;
                        objects[part].work[3] = 96;
                        objects[part].work[4] = 64;
                        objects[part].work[5] = 96;
                        objects[part].work[8] = slRandom();
                        objects[part].work[9] = 0x3000;
                        objects[part].work[10] = 8;
                        objects[part].work[11] = 96;
                        objects[part].work[12] = 64;
                        objects[part].work[13] = 96;
                    }
                } else {
                    part = new_object(15, &objects[object].position, 0x2002, 1);
                    if (part >= 0) {
                        objects[part].work[3] = 96;
                        objects[part].work[4] = 64;
                        objects[part].work[5] = 96;
                    }
                }
                objects[object].work[16] = objects[object].life >> 9;
                if (objects[object].work[16] <= 3)
                    objects[object].work[16] = 4;
            }
        }
        if (!objects[object].life) {
            objects[object].step = 4;
            objects[object].work[0] = 0;
            objects[object].work[31] = 64;
        }
        if (objects[object].life >= 0)
            draw_ship_shield(object, 0);
    }
}


