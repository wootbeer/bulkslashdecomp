/* Stage */
#include "stage.h"

extern s16 data_06021FC4, data_0605EFB0[], ear[], demo_pads[];
extern Camera cameras[4];
extern u16 camera, continue_step[];
extern u8 data_06091000[];
extern void slBack1ColSet(), slLoadTranslate(), slRotY(), slRotZ(), slDMACopy(), slDMAWait();
extern s32 stop_color_fade(), slCalcPoint(), slPopMatrix(), slPushUnitMatrix(), fill_text(), text_locate();

void slave_done(void)
{
    slave_steps++;
}

void show_time_bar(u16 which)
{
    if (data_06021FC4)
        slBack1ColSet(0x25E3FFFE, which);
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

void load_demo_pad(void)
{
    slDMACopy(data_06091000, demo_pads, 0x1000);
    slDMAWait();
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

void split_digits(s32 which, s8 *to)
{
    s32 i, value, value2;

    *to = 0;
    for (i = 1; i <= 7; i++) {
        value = (u32)which / 10;
        value2 = which - value * 10;
        to[i] = value2;
        which = value;
    }
}

void draw_big_number(s16 *to, u8 *to2, u16 amount)
{
    s16 *p;
    s16 value, i;
    u16 value2;
    s32 value3;

    value = 0;
    i = 7;
    do {
        if (to2[i] || value) {
            value2 = to2[i] + amount;
            value++;
        } else
            value2 = amount + 10;
        *to = value2;
        value3 = value2 + 16;
        p = to;
        p[64] = value3;
        to++;
        i--;
        if (!i)
            value++;
    } while (i >= 0);
}
