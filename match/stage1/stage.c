/* Stage */
#include "stage.h"

typedef struct Sprite { u8 pad[6]; u16 color; u8 pad2[22]; u16 depth; struct Sprite *next; } Sprite;
extern Sprite **data_060FFC38;
extern u8 data_06027294[], data_06091000[];
extern s16 data_0605DEEE, data_06021FC4, data_0605EFB0[], ear[], demo, demo_pads[], pad_now_copy, frame_count;
extern Camera cameras[4];
extern u16 camera, pad_before, pad_new, pad_new_copy, pad_now[], continue_step[];
extern void memcpy(), slBack1ColSet(), slLoadTranslate(), slRotY(), slRotZ(), slDMACopy(), slDMAWait();
extern s32 stop_color_fade(), slCalcPoint(), slPopMatrix(), slPushUnitMatrix(), slDispSprite(), fill_text(), text_locate();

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

void show_time_bar(u16 color)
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

s32 demo_pad(u16 frame)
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

void draw_pause_or_demo(s16 which)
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

void reset_continue(s32 which)
{
    if (!which) {
        continue_step[0] = 0;
        continue_step[1] = (continue_step[2] = (continue_step[3] = (continue_step[4] = 0)));
    } else {
        continue_step[0] = 0;
        continue_step[1] = 10;
        continue_step[2] = 1;
        continue_step[3] = 0;
        continue_step[4] = which;
    }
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
