/* Debug */
#include "stage.h"

typedef struct { u8 id, x; u16 data; } PadData;
extern u8 data_06043D7C[], debug_text_n[], debug_text_p[], debug_text_u[], debug_text_y[], debug_text_z[], free_object_count, free_flyby_count;
extern u8 free_effect_count;
extern Object objects[112];
extern s16 *data_0605A210, camera_wanted;
extern Player player;
extern PadData *pads;
extern s8 data_06067D80[], debug_show_balls;
extern u16 paused, camera, data_06069E4E;
extern Camera cameras[4];
extern s32 data_06069E40[];
extern void slPrint(), debug_text_x(), slRotY(), slRotX(), slGetTranslate(), slLoadTranslate(), slRotZ(), slPrintFX();
extern s32 text_locate(), print_hex_4(), print_hex_2(), slTranslate(), slPushUnitMatrix(), slPopMatrix(), new_object(), free_objects_from_kind();
extern s32 clear_shots(), slCalcPoint(), angles_to_vector(), collide_with_map(), slLocate(), slRandom();

void debug_clear(u16 x, u16 y)
{
    u8 i;

    for (i = 0; i <= 7; i++)
        slPrint(data_06043D7C, text_locate((u8)x, (u8)(i + y)));
}

void debug_draw_box(u16 x, u16 y)
{
    s8 values[16];
    s8 values2[16];
    s8 values3[16];
    u8 i, value, value2;

    values[0] = 23;
    values[1] = 21;
    values[2] = 21;
    values[3] = 21;
    values[4] = 21;
    values[5] = 21;
    values[6] = 21;
    values[7] = 21;
    values[8] = 21;
    values[9] = 21;
    values[10] = 21;
    values[11] = 24;
    values[12] = 0;
    values2[0] = 22;
    values2[1] = 32;
    values2[2] = 32;
    values2[3] = 32;
    values2[4] = 32;
    values2[5] = 32;
    values2[6] = 32;
    values2[7] = 32;
    values2[8] = 32;
    values2[9] = 32;
    values2[10] = 32;
    values2[11] = 22;
    values2[12] = 0;
    values3[0] = 25;
    values3[1] = 21;
    values3[2] = 21;
    values3[3] = 21;
    values3[4] = 21;
    values3[5] = 21;
    values3[6] = 21;
    values3[7] = 21;
    values3[8] = 21;
    values3[9] = 21;
    values3[10] = 21;
    values3[11] = 26;
    values3[12] = 0;
    slPrint(values, text_locate((u8)x, (u8)y));
    for (i = 1; i < 7; i++)
        slPrint(values2, text_locate((u8)x, (u8)(i + y)));
    value = i + y;
    slPrint(values3, text_locate((u8)x, value));
    slPrint(debug_text_x, text_locate(value2 = x + 1, (u8)(y + 1)));
    slPrint(debug_text_y, text_locate(value2, (u8)(y + 2)));
    slPrint(debug_text_z, text_locate(value2, (u8)(y + 3)));
    slPrint(debug_text_n, text_locate(value2, (u8)(y + 4)));
    slPrint(debug_text_p, text_locate(value2, (u8)(y + 5)));
    slPrint(debug_text_u, text_locate(value2, (u8)(y + 6)));
}

void debug_draw_numbers(u8 number)
{
    print_hex_4(objects[number].work[4] + objects[number].position.x >> 16, text_locate((u8)(objects[number].work[30] + 5), (u8)(objects[number].work[31] + 1)));
    print_hex_4(objects[number].work[5] + objects[number].position.y >> 16, text_locate((u8)(objects[number].work[30] + 5), (u8)(objects[number].work[31] + 2)));
    print_hex_4(objects[number].work[6] + objects[number].position.z >> 16, text_locate((u8)(objects[number].work[30] + 5), (u8)(objects[number].work[31] + 3)));
    print_hex_4(data_0605A210[0], text_locate((u8)(objects[number].work[30] + 7), (u8)(objects[number].work[31] + 4)));
    print_hex_4(data_0605A210[1], text_locate((u8)(objects[number].work[30] + 7), (u8)(objects[number].work[31] + 5)));
    print_hex_2(free_effect_count, text_locate((u8)(objects[number].work[30] + 5), (u8)(objects[number].work[31] + 6)));
    print_hex_4((free_flyby_count << 8) + free_object_count, text_locate((u8)(objects[number].work[30] + 7), (u8)(objects[number].work[31] + 6)));
}

void obj_debug(u8 number)
{
    s8 mark[2] = {35, 0};
    u8 digits[5] = {5, 5, 5, 4, 4};
    s16 decimal[5] = {10000, 1000, 100, 10, 1};
    s16 hex[4] = {0x1000, 0x100, 0x10, 1};
    u16 pad, pressed, i;
    s16 sign;

    if (objects[number].flags > 0) {
        objects[number].flags |= 0xC000;
        objects[number].hit_by = 0;
        objects[number].model = 15;
        objects[number].shape = 0;
        objects[number].radius = 0;
        objects[number].turn_order = 6;
        objects[number].step = 1;
        objects[number].work[1] = 0;
        objects[number].work[2] = 0;
        objects[number].work[3] = 3;
        objects[number].work[4] = 0;
        objects[number].work[5] = 16;
        objects[number].work[6] = 256;
        objects[number].work[30] = 1;
        objects[number].work[31] = 1;
        objects[number].work[28] = 1;
        objects[number].work[29] = 1;
        debug_draw_box((u16)objects[number].work[28], (u16)objects[number].work[30]);
        debug_draw_numbers(number);
        return;
    }
    slPushUnitMatrix();
    slTranslate(player.position.x, player.position.y, player.position.z);
    slRotY(player.yaw);
    slRotX((s16)(player.pitch + player.tilt));
    slTranslate(objects[number].work[4] << 16, objects[number].work[5] << 16, objects[number].work[6] << 16);
    slGetTranslate(&objects[number].position);
    slPopMatrix();
    objects[number].angle.x = -(player.pitch + player.tilt);
    objects[number].angle.y = -player.yaw;
    if (objects[number].step)
        debug_draw_numbers(number);
    if (!paused)
        return;
    pad = pads->data;
    pressed = pad | ~objects[number].work[1];
    switch (objects[number].step) {
    case 1:
        if (objects[number].work[30] != objects[number].work[28] || objects[number].work[31] != objects[number].work[29]) {
            debug_clear((u16)objects[number].work[28], (u16)objects[number].work[29]);
            debug_draw_box((u16)objects[number].work[30], (u16)objects[number].work[31]);
        }
        if (!(pad & 0x10)) {
            objects[number].work[28] = objects[number].work[30];
            objects[number].work[29] = objects[number].work[31];
            if (!((pad >> 12) & 1) && objects[number].work[31] > 0)
                objects[number].work[31]--;
            if (!((pad >> 13) & 1) && objects[number].work[31] <= 20)
                objects[number].work[31]++;
            if (!((pad >> 14) & 1) && objects[number].work[30] > 0)
                objects[number].work[30]--;
            if (!(pad >> 15) && objects[number].work[30] <= 27)
                objects[number].work[30]++;
        } else {
            if (!(pad >> 15))
                objects[number].work[4] += 8;
            if (!((pad >> 14) & 1))
                objects[number].work[4] -= 8;
            if (!((pad >> 12) & 1))
                objects[number].work[5] -= 8;
            if (!((pad >> 13) & 1) && objects[number].work[5] < 16)
                objects[number].work[5] += 8;
            if (!(pad & 0x80))
                objects[number].work[6] += 8;
            if (!(pad & 8))
                objects[number].work[6] -= 8;
        }
        if (!(pressed & 0x500)) {
            free_objects_from_kind(1);
            clear_shots();
            for (i = 0; i < 1024; i++)
                data_06067D80[i] = 0;
        } else {
            if (!((pressed >> 10) & 1))
                new_object(data_0605A210[0], &objects[number].position, data_0605A210[1], 0);
            if (!(pressed & 0x40)) {
                debug_show_balls = ~debug_show_balls;
                objects[number].work[4] = 0;
                objects[number].work[5] = 16;
                objects[number].work[6] = 256;
            }
        }
        break;
    case 2:
        debug_draw_numbers(number);
        if (!(objects[number].unknown_7A & 16))
            if (objects[number].work[3] < 3)
                slPrint(mark, text_locate((u8)(objects[number].work[30] + objects[number].work[2] + 6), (u8)(objects[number].work[31] + objects[number].work[3] + 1)));
            else
                slPrint(mark, text_locate((u8)(objects[number].work[30] + objects[number].work[2] + 7), (u8)(objects[number].work[31] + objects[number].work[3] + 1)));
        if (!((pressed >> 12) & 1)) {
            i = digits[objects[number].work[3]];
            objects[number].work[3]--;
            if (objects[number].work[3] < 3)
                objects[number].work[3] = 4;
            if (digits[objects[number].work[3]] != i)
                if (digits[objects[number].work[3]] < i) {
                    if (objects[number].work[2] > 0)
                        objects[number].work[2]--;
                } else
                    objects[number].work[2]++;
        }
        if (!((pressed >> 13) & 1)) {
            i = digits[objects[number].work[3]];
            objects[number].work[3]++;
            if (objects[number].work[3] > 4)
                objects[number].work[3] = 3;
            if (digits[objects[number].work[3]] != i)
                if (digits[objects[number].work[3]] < i) {
                    if (objects[number].work[2] > 0)
                        objects[number].work[2]--;
                } else
                    objects[number].work[2]++;
        }
        if (!((pressed >> 14) & 1)) {
            objects[number].work[2]--;
            if (objects[number].work[2] < 0)
                objects[number].work[2] = digits[objects[number].work[3]] - 1;
        }
        if (!(pressed >> 15)) {
            objects[number].work[2]++;
            if (objects[number].work[2] >= digits[objects[number].work[3]])
                objects[number].work[2] = 0;
        }
        sign = 0;
        if (!((pressed >> 10) & 1))
            sign = 1;
        if (!((pressed >> 8) & 1))
            sign = -1;
        if (sign) {
            objects[number].unknown_7A = 16;
            switch (objects[number].work[3]) {
            case 0:
                objects[number].position.x += decimal[objects[number].work[2]] * sign << 16;
                break;
            case 1:
                objects[number].position.y += decimal[objects[number].work[2]] * sign << 16;
                break;
            case 2:
                objects[number].position.z += decimal[objects[number].work[2]] * sign << 16;
                break;
            case 3:
                data_0605A210[0] += hex[objects[number].work[2]] * sign;
                break;
            case 4:
                data_0605A210[1] += hex[objects[number].work[2]] * sign;
                break;
            }
        }
        break;
    }
    if (!((pressed >> 9) & 1)) {
        objects[number].step++;
        objects[number].unknown_7A = 0;
        if (objects[number].step == 3) {
            debug_clear((u16)objects[number].work[30], (u16)objects[number].work[31]);
            objects[number].step = 0;
        } else
            debug_draw_box((u16)objects[number].work[30], (u16)objects[number].work[31]);
    }
    objects[number].work[1] = pad;
    objects[number].unknown_7A++;
}

void camera_task(void)
{
    camera = camera_wanted;
    if (data_06069E4E)
        camera = data_06069E4E;
    cameras[0].position.x = player.position.x;
    cameras[0].position.y = player.position.y;
    cameras[0].position.z = player.position.z;
    cameras[0].pitch = 0;
    cameras[0].yaw = 0x4000 - player.yaw;
    cameras[0].roll = player.pitch + player.tilt - 1536;
    cameras[0].distance = 0x8C0000;
    cameras[0].height = (player.camera_height * 30 << 2) * 2;
    slPushUnitMatrix();
    slLoadTranslate(cameras[camera].position.x, cameras[camera].position.y, cameras[camera].position.z);
    slRotY((s16)(-cameras[camera].yaw));
    slRotZ((s16)(-0x8000 - cameras[camera].roll));
    slCalcPoint(cameras[camera].distance - 0xC80000, cameras[camera].height, 0, data_06069E40);
    slPopMatrix();
}

void obj_debug_walk(s8 object)
{
    s32 *p;
    s32 values[6];
    s32 collide_with_map2;
    u16 value2;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7EA0;
        objects[object].hit_by |= -32640;
        objects[object].model = 54;
        objects[object].shape = 0;
        objects[object].radius = 20;
        objects[object].shape = 1;
        objects[object].radius = 48;
        objects[object].height = 16;
        objects[object].turn_order = 7;
        objects[object].points = 20;
        objects[object].life = 64;
        objects[object].work[16] = (slRandom() & 31) + 16;
        objects[object].unknown_7A = 900;
        angles_to_vector(objects[object].angle.y, 0, 0x20000, &objects[object].speed);
        objects[object].position.x &= -0x80000;
        objects[object].position.z &= -0x80000;
        objects[object].work[31] = 12;
        objects[object].angle.y = 0x4000;
        *((u16 *)(&camera_wanted)) = 2;
        cameras[2].yaw = objects[object].angle.y;
        cameras[2].roll = -2048;
        cameras[2].distance = 0xC00000;
        cameras[2].height = 0x200000;
    } else {
        values[2] = 0;
        values[1] = 0;
        values[0] = 0;
        value2 = *((u16 *)(*((s32 *)(&pads)) + 2));
        if (!((value2 >> 12) & 1))
            angles_to_vector(objects[object].angle.y, 0, objects[object].work[31] * 0x10000, values);
        if (!((value2 >> 13) & 1))
            angles_to_vector(objects[object].angle.y + 0x8000, 0, objects[object].work[31] * 0x10000, values);
        if (!((u16)(value2 & 0x4000)))
            angles_to_vector(objects[object].angle.y + 0x4000, 0, objects[object].work[31] * 0x10000, values);
        if (!(value2 >> 15))
            angles_to_vector(objects[object].angle.y - 0x4000, 0, objects[object].work[31] * 0x10000, values);
        if (!(value2 & 8))
            objects[object].angle.y += 512;
        if (!(value2 & 128))
            objects[object].angle.y -= 512;
        if (!((value2 >> 9) & 1))
            objects[object].speed.y = -0x100000;
        cameras[2].yaw = objects[object].angle.y;
        objects[object].speed.x = values[0];
        objects[object].speed.z = values[2];
        collide_with_map2 = collide_with_map(&objects[object].position, &objects[object].speed, 48, 16);
        print_hex_4(collide_with_map2, slLocate(10, 42));
        slPrintFX(objects[object].speed.x, slLocate(20, 48));
        slPrintFX(objects[object].speed.y, slLocate(20, 49));
        slPrintFX(objects[object].speed.z, slLocate(20, 50));
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        if (collide_with_map2 < 0)
            objects[object].speed.y += 0x10000;
        cameras[2].position.x = objects[object].position.x;
        cameras[2].position.y = objects[object].position.y;
        cameras[2].position.z = objects[object].position.z;
    }
}
