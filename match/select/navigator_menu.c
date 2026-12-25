/* Navigator menu */
#include "menu.h"

typedef struct { s16 step, move, choice, part, silent, time, frame, wait, typing, type_frames, type_at, type_column, type_row, type_color, briefing_frame, briefing_wait; } SelectMenu;
extern s32 animation_data, animation_size, animation_to, data_060FFD30, data_060FFD34, data_060FFD40, data_060FFD44;
extern s16 animation_frames_left, data_06014F80, data_06039D10, data_060FFD50, data_060FFD52, navigator, select_result, data_06014F88;
extern s16 menu_frames, menu_pad_new;
extern u8 navigators_cleared[], data_0602AF64[];
extern SelectMenu data_06014F7C;
extern u16 stages_cleared;
extern s32 clear_screens(), color_fade_task(), fill_text(), new_part(), put_picture_256(), send_palettes(), slDynamicFrame(), slScrAutoDisp();
extern s32 start_color_fade(), voice_open(), read_menu_pad(), sound_play(), voice_play(), voice_close(), soft_reset_asked(), stage_menu();
extern s32 start_color_offset_fade();
extern void free(), load_animation(), slBack1ColSet(), slCharNbg0(), slCharNbg1(), slCharNbg2(), slColRate(), slColorCalc(), slColorCalcOn();
extern void slMapNbg0(), slMapNbg1(), slMapNbg2(), slPageNbg0(), slPageNbg1(), slPageNbg2(), slPlaneNbg0(), slPlaneNbg1(), slPlaneNbg2();
extern void slPriority(), slScrTransparent(), slSetScrTVMode(), slSpriteCCalcCond(), slSpriteCCalcNum(), slSpriteColMode(), slSpriteType();
extern void slSynch(), slTVOff(), slVRAMMode(), menu_frame(), slTVOn();

void start_animation(s16 which)
{
    s32 unused[2];
    s32 value, animation_data_now;

    animation_data_now = animation_data + 6;
    animation_size = *((s16 *)animation_data_now) * 0x10000 + *((u16 *)(animation_data + 8));
    animation_data_now = which * 2 + 10;
    value = *((u16 *)(animation_data_now + animation_data));
    animation_frames_left = *((s16 *)(value + animation_data));
}

s32 next_cleared_navigator(s16 number, s16 value)
{
    do {
        number += value;
        if (number > 7)
            number = 0;
        if (number < 0)
            number = 7;
    } while (!(number <= 6 && navigators_cleared[number]) && number != 7);
}

void init_navigator_menu(void)
{
    s16 *p;
    s32 values[6];
    s32 i, navigators_cleared2, free_now;

    slTVOff();
    slSynch();
    clear_screens();
    slSetScrTVMode(0);
    slDynamicFrame(1);
    slVRAMMode(3);
    slCharNbg0(16, 0);
    slPageNbg0(0x25E60000, 2048, 0xC000);
    slMapNbg0(0x25E6E000, 0x25E6E000, 0x25E6E000, 0x25E6E000);
    slPlaneNbg0(0);
    p = 0x25E6DFC0;
    for (i = 0; i <= 31; i++) {
        *p = 0;
        p++;
    }
    p = 0x25E6E000;
    for (i = 0; i <= 4095; i++) {
        *p = 1790;
        p++;
    }
    slCharNbg1(16, 0);
    slPageNbg1(0x25E40000, 1536, 0xC000);
    slMapNbg1(0x25E4E000, 0x25E4E000, 0x25E4E000, 0x25E4E000);
    slPlaneNbg1(0);
    slCharNbg2(0, 0);
    slPageNbg2(0x25E50000, 3072, 0xC000);
    slMapNbg2(0x25E5E000, 0x25E5E000, 0x25E5E000, 0x25E5E000);
    slPlaneNbg2(0);
    fill_text(0x25E5E000, 64, 64, 0);
    slScrTransparent(2);
    slColorCalc(0);
    slSpriteCCalcCond(2);
    slSpriteCCalcNum(4);
    slColorCalc(64);
    slColorCalcOn(64);
    slPriority(3, 2);
    slPriority(1, 1);
    slPriority(0, 1);
    slPriority(-7, 3);
    slPriority(-8, 4);
    slColRate(-7, 16);
    slSpriteType(2);
    slSpriteColMode(1);
    slBack1ColSet(0x25E7FFFE, 0x8000);
    start_color_fade(1, 0, 0x1000, 2048, 0, 0);
    color_fade_task();
    send_palettes();
    data_060FFD30 = (data_060FFD34 = (data_060FFD40 = (data_060FFD44 = 0)));
    data_060FFD50 = (data_060FFD52 = 0);
    select_result = 0;
    values[0] = 0;
    values[1] = 0;
    values[2] = 0x2000000;
    new_part(13, values, 0, 0);
    new_part(14, values, 0, 0);
    new_part(15, values, 0, 0);
    if (0 > navigator)
        navigator = 0;
    *((s16 *)free) = 0;
    *((s16 *)((u8 *)free + 4)) = 7;
    navigators_cleared2 = navigator;
    for (i = 0; 6 >= i; i++) {
        if (navigators_cleared[navigators_cleared2])
            data_06014F80 = navigators_cleared2;
        else {
            navigators_cleared2++;
            if (navigators_cleared2 > 6)
                navigators_cleared2 = 0;
            continue;
        }
        break;
    }
    free_now = (u8 *)free;
    *((s16 *)(free_now + 12)) = 0;
    animation_data = 0x270000;
    animation_to = 0x25E60000;
    data_06039D10 = 3600;
    put_picture_256(635888290, 20, 20, 0x4000);
    start_animation(*((s16 *)((u8 *)free + 4)));
    load_animation(*((s16 *)((u8 *)free + 4)), *((s16 *)((u8 *)free + 12)));
    start_color_fade(1, *((s16 *)((u8 *)free + 4)) * 64 + 1024, 0x1400, 64, 0, 0);
    voice_open(data_0602AF64);
    slScrAutoDisp(0x180007);
}

void navigator_menu_step(void)
{
    s16 times1[4] = {10, 16, 22, 0};
    s16 times2[4] = {6, 4, 14, 0};
    s16 times3[2] = {35, 0};
    s16 times4[2] = {24, 0};
    s16 times5[2] = {24, 0};
    s16 times6[2] = {19, 0};
    s16 times7[6] = {6, 4, 12, 8, 0};
    s16 *times[7] = {times1, times2, times3, times4, times5, times6, times7};
    u16 pad;
    s32 up, down;

    if (!(menu_frames & 3))
        if (!data_06014F7C.step) {
            pad = read_menu_pad();
            up = pad & 0x1000;
            if (!up) {
                data_06014F7C.choice = next_cleared_navigator(data_06014F7C.choice, -1);
                if (data_06014F7C.choice <= 6) {
                    load_animation(data_06014F7C.choice, 0);
                    start_color_fade(1, data_06014F7C.choice * 64 + 1024, 0x1400, 64, up, up);
                }
                sound_play(0);
            }
            down = pad & 0x2000;
            if (!down) {
                data_06014F7C.choice = next_cleared_navigator(data_06014F7C.choice, 1);
                if (data_06014F7C.choice <= 6) {
                    load_animation(data_06014F7C.choice, 0);
                    start_color_fade(1, data_06014F7C.choice * 64 + 1024, 0x1400, 64, down, down);
                }
                sound_play(0);
            }
            if (3584 != (menu_pad_new & 3584)) {
                if (data_06014F7C.choice <= 6) {
                    data_06014F7C.step = 1;
                    data_06014F7C.part = 0;
                    data_06014F7C.silent = 0;
                    data_06014F7C.time = times[data_06014F7C.choice][0];
                    data_06014F7C.frame = 0;
                    navigator = data_06014F7C.choice;
                    voice_play(navigator * 8, 0);
                } else {
                    navigator = -1;
                    select_result = 1;
                }
                sound_play(1);
            }
            if (!(menu_pad_new & 256) && !stages_cleared)
                select_result = -1;
        } else
            switch (data_06014F7C.step) {
            case 1:
                if (!data_06014F7C.silent) {
                    load_animation(data_06014F7C.choice, data_06014F7C.frame++);
                    if (data_06014F7C.frame == 12)
                        if (data_06014F7C.time > 3)
                            data_06014F7C.frame = 1;
                        else
                            data_06014F7C.frame = 9;
                } else if (data_06014F7C.frame != 1 && data_06014F7C.frame != 9) {
                    load_animation(data_06014F7C.choice, data_06014F7C.frame++);
                    if (data_06014F7C.frame == 12)
                        data_06014F7C.frame = 1;
                }
                if (data_06014F7C.step > 0 && !(--data_06014F7C.time)) {
                    data_06014F7C.part++;
                    data_06014F7C.silent ^= 1;
                    data_06014F7C.time = times[data_06014F7C.choice][data_06014F7C.part];
                    if (!data_06014F7C.time)
                        data_06014F7C.step++;
                }
                break;
            case 2:
                if (data_06014F7C.silent)
                    if (data_06014F7C.frame == 12)
                        select_result = 1;
                    else
                        load_animation(data_06014F7C.choice, data_06014F7C.frame++);
                else
                    select_result = 1;
                break;
            }
}

void end_navigator_menu(void)
{
    s32 i;

    i = 0;
    do {
        i++;
        menu_frame();
    } while (i <= 31);
    voice_close();
}

void navigator_menu(void)
{
    Vector value = {-256, -256, -256};
    Vector value2 = {0, 0, 0};
    Vector value3 = {-80, -80, -80};

    do {
        if (soft_reset_asked())
            break;
        init_navigator_menu();
        start_color_offset_fade(0, 71, 16, &value, &value2);
        slSynch();
        slTVOn();
        slSynch();
        for (;;) {
            if (select_result)
                break;
            menu_frame();
            navigator_menu_step();
            if (soft_reset_asked())
                select_result = -1;
        }
        start_color_offset_fade(0, 71, 16, &value2, &value);
        end_navigator_menu();
        if (select_result < 0)
            break;
        stage_menu();
    } while (select_result < 0);
}
