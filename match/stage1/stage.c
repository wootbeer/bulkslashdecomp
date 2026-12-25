/* Stage */
#include "stage.h"

typedef struct Sprite { u8 pad[6]; u16 color; u8 pad2[22]; u16 depth; struct Sprite *next; } Sprite;
extern Sprite **data_060FFC38;
extern s16 data_0605DEEE, data_06021FC4, data_0605EFB0[], room, stage, ear[], demo, demo_pads[], pad_now_copy, frame_count, continue_step[];
extern s16 continue_wait, message_wanted;
extern Player player;
extern s8 object_destroyed[];
extern Camera cameras[4];
extern u16 camera, pad_before, pad_new, pad_new_copy, pad_now[], button_down, button_up, button_up_2, data_06023430, data_06023432;
extern u16 data_0602356E[], data_060235E8[], button_down_2[];
extern u8 data_06091000[];
extern void slBack1ColSet(), start_masked_color_fade(), slLoadTranslate(), slRotY(), slRotZ(), slDMACopy(), slDMAWait();
extern s32 stop_color_fade(), new_object(), start_color_fade(), slCalcPoint(), slPopMatrix(), slPushUnitMatrix(), slDispSprite(), fill_text();
extern s32 say_line(), slLocate(), text_locate();

void fade_far_sprites(void)
{
    s16 shades[32] = {2048, 2048, 2048, 2048, 2048, 2048, 4096, 4096, 4096, 4096, 4096, 4096, 6144, 6144, 6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192, 10240, 10240, 10240, 10240, 10240, 12288, 12288, 12288, 12288, 12288};
    Sprite **list;
    Sprite *sprite;
    s16 *row;
    u16 i, shade;

    list = data_060FFC38;
    list += data_0605DEEE;
    for (i = 0; i < 32; i += 16) {
        row = &shades[i];
        for (sprite = *(list++); sprite; sprite = sprite->next)
            sprite->color |= row[(sprite->depth >> 4) & 15];
    }
    shade = shades[31];
    for (i = 0; i < 4; i++) {
        for (sprite = *(list++); sprite; sprite = sprite->next)
            sprite->color |= shade;
    }
}

void slave_done(void)
{
    slave_steps++;
}

s32 show_time_bar(color)
    u16 color;
{
    if (data_06021FC4)
        slBack1ColSet(0x25E3FFFE, color);
}

void stop_stage_fades(void)
{
    s16 i, value;

    for (i = 0; i <= 3; i++) {
        value = data_0605EFB0[i];
        if (value >= 0)
            stop_color_fade(value);
        data_0605EFB0[i] = 0;
    }
}

void init_stage_effects(void)
{
    switch (stage) {
    case 0:
        start_color_fade(5, 0x16F3, 0x16F3, 6, 0, 4);
        break;
    case 1:
        start_masked_color_fade(1536, 0x1600, 144, 0, 8, 0x4000);
        start_masked_color_fade(1792, 0x1700, 64, 128, 4, 96);
        start_color_fade(5, 0x175B, 0x175B, 5, 0, 4);
        break;
    case 3:
        start_color_fade(5, 0x1633, 0x1633, 4, 0, -4);
        start_color_fade(5, 0x1643, 0x1643, 4, 0, -4);
        start_color_fade(5, 0x1653, 0x1653, 4, 0, -4);
        start_color_fade(5, 0x1663, 0x1663, 4, 0, -4);
        start_color_fade(5, 0x1673, 0x1673, 4, 0, -4);
        start_color_fade(5, 0x1683, 0x1683, 4, 0, -4);
        start_color_fade(5, 0x16A2, 0x16A2, 8, 0, -6);
        start_color_fade(5, 5810, 5810, 8, 0, -6);
        start_color_fade(5, 0x16C2, 0x16C2, 3, 0, -8);
        break;
    case 4:
        start_color_fade(5, 0x1727, 0x1727, 5, 0, 4);
        start_color_fade(5, 0x175B, 0x175B, 5, 0, 6);
        start_color_fade(4, 1582, 0x162E, 1, 0, 8);
        break;
    case 6:
        start_color_fade(0, 6000, 6000, 16, 0, 0);
        start_color_fade(5, 0x1712, 0x1712, 4, 0, -2);
        start_masked_color_fade(1792, 0x1700, 16, 0, 8, 0x1400);
        start_masked_color_fade(1872, 0x1750, 32, 0, 8, 0x1400);
        start_color_fade(4, 1554, 5650, 1, 0, 12);
        start_color_fade(4, 1653, 0x1675, 1, 0, 12);
        start_color_fade(4, 1682, 0x1692, 1, 0, 12);
        start_color_fade(5, 0x1632, 0x1632, 4, 0, 2);
        new_object(8, &player.position, 0, -1);
        new_object(9, &player.position, 0, -1);
        room = 0;
        object_destroyed[0] = 0;
        object_destroyed[1] = 0;
        break;
    }
}

void place_ear(void)
{
    Vector place;

    slPushUnitMatrix();
    slLoadTranslate(cameras[camera].position.x, cameras[camera].position.y, cameras[camera].position.z);
    slRotY((s16)(-cameras[camera].yaw));
    slRotZ((s16)(-0x8000 - cameras[camera].roll));
    slCalcPoint(cameras[camera].distance - 4587520, cameras[camera].height, 0, &place);
    ear[0] = (u32)place.x >> 16;
    ear[1] = (u32)place.y >> 16;
    ear[2] = (u32)place.z >> 16;
    slPopMatrix();
}

s32 demo_pad(frame)
    u16 frame;
{
    s16 *demo_pads_now;
    s32 result;
    u32 value;

    demo_pads_now = demo_pads;
    result = 0;
    if (frame <= 2047)
        if (demo > 0) {
            if (!(pad_new & 2048))
                result = 1;
            pad_now[0] = (value = demo_pads_now[frame]);
            pad_new = value | ~pad_before;
            pad_now_copy = value;
            pad_new_copy = pad_new;
        } else
            demo_pads_now[frame] = pad_now[0];
    return result;
}

void load_demo_pad(void)
{
    slDMACopy(data_06091000, demo_pads, 0x1000);
    slDMAWait();
}

void draw_pause_or_demo(which)
    s16 which;
{
    s32 values[4];
    s16 values2[6];
    s16 values3[6];

    values2[0] = 676;
    values2[1] = 128;
    values2[2] = 0x4180;
    values2[3] = 0;
    values2[4] = 2562;
    values3[0] = 660;
    values3[1] = 128;
    values3[2] = 0x4180;
    values3[3] = 0;
    values3[4] = 2562;
    values[0] = 0;
    values[1] = 0;
    values[2] = 0x460000;
    values[3] = 0xFFFF;
    if (!which)
        slDispSprite(values, values2, 0);
    else if (frame_count & 16)
        slDispSprite(values, values3, 0);
}

s32 reset_continue(which)
    s32 which;
{
    if (!which) {
        ((u16 *)continue_step)[0] = 0;
        ((u16 *)continue_step)[1] = (((u16 *)continue_step)[2] = (((u16 *)continue_step)[3] = (((u16 *)continue_step)[4] = 0)));
    } else {
        ((u16 *)continue_step)[0] = 0;
        ((u16 *)continue_step)[1] = 10;
        ((u16 *)continue_step)[2] = 1;
        ((u16 *)continue_step)[3] = 0;
        ((u16 *)continue_step)[4] = which;
    }
}

s32 continue_task(pad)
    u16 pad;
{
    s32 values[5];

    values[0] = 4;
    values[1] = 3;
    values[2] = 2;
    values[3] = 1;
    values[4] = 0;
    continue_step[3] = 0;
    if (continue_step[0])
        return continue_step[0];
    if (continue_wait) {
        continue_wait--;
        if (!continue_wait) {
            fill_text(text_locate(0, 0), 32, 40, 0);
            fill_text(slLocate(0, 80), 16, 40, 0);
            fill_text(slLocate(20, 64), 32, 20, 0);
            message_wanted = 7;
        }
        return continue_step[0];
    }
    if (continue_step[2] > 8 && continue_step[1] <= 8 && ~pad & 1792)
        continue_step[2] = 100;
    if (!((pad >> 11) & 1)) {
        continue_step[0] = 1;
        continue_step[3] = 1;
        say_line(8, 0);
        return continue_step[0];
    }
    if (continue_step[2] > 48) {
        continue_step[2] = 0;
        continue_step[3] = 1;
        continue_step[1]--;
        if (continue_step[1] >= 0) {
            message_wanted = 8;
            if (continue_step[1] & 1)
                say_line(7, *((s32 *)((u8 *)values + (continue_step[1] & 14) * 2)));
        } else {
            message_wanted = 9;
            continue_step[0] = -1;
        }
    }
    continue_step[2]++;
    return continue_step[0];
}

void clear_bonus(void)
{
    fill_text(text_locate(12, 2), 20, 18, 0);
}

void split_digits(s32 number, s8 *where)
{
    s32 i, value, value2;

    *where = 0;
    for (i = 1; i <= 7; i++) {
        value = (u32)number / 10;
        value2 = number - value * 10;
        where[i] = value2;
        number = value;
    }
}

void draw_big_number(s16 *where, u8 *digits, u16 character)
{
    s16 *p;
    s16 value, i;
    u16 value2;
    s32 value3;

    value = 0;
    i = 7;
    do {
        if (digits[i] || value) {
            value2 = digits[i] + character;
            value++;
        } else
            value2 = character + 10;
        *where = value2;
        value3 = value2 + 16;
        p = where;
        p[64] = value3;
        where++;
        i--;
        if (!i)
            value++;
    } while (i >= 0);
}

void read_stick(s16 *left_right, s16 *up_down)
{
    *left_right = (*up_down = 0);
    if (!player.form) {
        if (!(pad_now[0] & button_up_2))
            *up_down = 1;
        if (!(pad_now[0] & button_down_2[0]))
            *up_down = -1;
        if (!(pad_now[0] & data_06023430))
            *left_right = -1;
        if (!(pad_now[0] & data_060235E8[0]))
            *left_right = 1;
    } else {
        if (!(pad_now[0] & button_up))
            *up_down = 1;
        if (!(pad_now[0] & button_down))
            *up_down = -1;
        if (!(pad_now[0] & data_06023432))
            *left_right = -1;
        if (!(pad_now[0] & data_0602356E[0]))
            *left_right = 1;
    }
}
