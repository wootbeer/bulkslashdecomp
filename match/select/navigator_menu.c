/* Navigator menu */
#include "menu.h"

extern s32 animation_data, animation_size, animation_to, VDP2_SCXIN0, VDP2_SCYIN0, VDP2_SCXIN1, VDP2_SCYIN1;
extern s16 animation_frames_left, menu_item, briefing_time, VDP2_SCXN2, VDP2_SCYN2, navigator, select_result, menu_frames, menu_pad_new;
extern u8 animation_buffer[], navigators_cleared[];
extern SelectMenu menu_state;
extern u16 stages_cleared;
extern void slDMACopy(), slDMAWait(), slBack1ColSet(), slCharNbg0(), slCharNbg1(), slCharNbg2(), slColRate(), slColorCalc(), slColorCalcOn();
extern void slMapNbg0(), slMapNbg1(), slMapNbg2(), slPageNbg0(), slPageNbg1(), slPageNbg2(), slPlaneNbg0(), slPlaneNbg1(), slPlaneNbg2();
extern void slPriority(), slScrTransparent(), slSetScrTVMode(), slSpriteCCalcCond(), slSpriteCCalcNum(), slSpriteColMode(), slSpriteType();
extern void slSynch(), slTVOff(), slVRAMMode(), menu_frame(), slTVOn();
extern s32 slTransferEntry(), clear_screens(), color_fade_task(), fill_text(), new_part(), put_picture_256(), send_palettes(), slDynamicFrame();
extern s32 slScrAutoDisp(), start_color_fade(), voice_open(), read_menu_pad(), sound_play(), voice_play(), voice_close(), soft_reset_asked();
extern s32 stage_menu(), start_color_offset_fade();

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

void load_animation(s16 which, s16 frame)
{
    u8 *base;
    u8 *list;
    u16 *p;
    s8 *from;
    s8 *to;
    s16 count, n, i, run;
    s8 value;
    s32 at;

    list = (u8 *)animation_data + *((u16 *)((at = which * 2 + 10) + animation_data));
    p = (u16 *)(list + frame * 6 + 4);
    from = (s8 *)(*(p++) << 16);
    from += animation_data;
    from += *p;
    n = *((s16 *)(list + frame * 6 + 2));
    if (n >= 0)
        if (!n) {
            slDMAWait();
            slDMACopy(from, animation_buffer, animation_size);
        } else {
            to = (s8 *)animation_buffer;
            do {
                count = *((u8 *)from) + 1;
                value = from[1];
                for (n = 0; n < count; n++)
                    *(to++) = value;
                from += 2;
            } while ((u32)to < (u32)(animation_size + (s32)animation_buffer));
        }
    else {
        to = (s8 *)animation_buffer;
        do {
            if (*from < 0) {
                count = (s8)(*(from++) & 127) + 1;
                for (n = 0; n < count;) {
                    if (*from < 0) {
                        run = (s8)(*(from++) & 127) + 1;
                        n++;
                        for (i = 0; i < run; i++)
                            *(to++) = *from;
                        from++;
                        n++;
                    } else {
                        run = *(from++) + 1;
                        n++;
                        for (i = 0; i < run; i++) {
                            *(to++) = *(from++);
                            n++;
                        }
                    }
                }
            } else
                to += *(from++) + 1;
        } while ((u32)to < (u32)(animation_size + (s32)animation_buffer));
    }
    slTransferEntry(animation_buffer, animation_to, (u16)animation_size);
    if (!(--(*((u16 *)(&animation_frames_left)))))
        *((u16 *)(&animation_frames_left)) = -1;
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
    return number;
}

void init_navigator_menu(void)
{
    s16 *p;
    s32 values[6];
    s32 i, navigators_cleared2;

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
    VDP2_SCXIN0 = (VDP2_SCYIN0 = (VDP2_SCXIN1 = (VDP2_SCYIN1 = 0)));
    VDP2_SCXN2 = (VDP2_SCYN2 = 0);
    select_result = 0;
    values[0] = 0;
    values[1] = 0;
    values[2] = 0x2000000;
    new_part(13, values, 0, 0);
    new_part(14, values, 0, 0);
    new_part(15, values, 0, 0);
    if (0 > navigator)
        navigator = 0;
    menu_state.step = 0;
    menu_state.choice = 7;
    navigators_cleared2 = navigator;
    for (i = 0; 6 >= i; i++) {
        if (navigators_cleared[navigators_cleared2])
            menu_item = navigators_cleared2;
        else {
            navigators_cleared2++;
            if (navigators_cleared2 > 6)
                navigators_cleared2 = 0;
            continue;
        }
        break;
    }
    menu_state.frame = 0;
    animation_data = 0x270000;
    animation_to = 0x25E60000;
    briefing_time = 3600;
    put_picture_256(635888290, 20, 20, 0x4000);
    start_animation(menu_state.choice);
    load_animation(menu_state.choice, menu_state.frame);
    start_color_fade(1, menu_state.choice * 64 + 1024, 0x1400, 64, 0, 0);
    voice_open("VCDM.DAT");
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
        if (!menu_state.step) {
            pad = read_menu_pad();
            up = pad & 0x1000;
            if (!up) {
                menu_state.choice = next_cleared_navigator(menu_state.choice, -1);
                if (menu_state.choice <= 6) {
                    load_animation(menu_state.choice, 0);
                    start_color_fade(1, menu_state.choice * 64 + 1024, 0x1400, 64, up, up);
                }
                sound_play(0);
            }
            down = pad & 0x2000;
            if (!down) {
                menu_state.choice = next_cleared_navigator(menu_state.choice, 1);
                if (menu_state.choice <= 6) {
                    load_animation(menu_state.choice, 0);
                    start_color_fade(1, menu_state.choice * 64 + 1024, 0x1400, 64, down, down);
                }
                sound_play(0);
            }
            if (3584 != (menu_pad_new & 3584)) {
                if (menu_state.choice <= 6) {
                    menu_state.step = 1;
                    menu_state.part = 0;
                    menu_state.silent = 0;
                    menu_state.time = times[menu_state.choice][0];
                    menu_state.frame = 0;
                    navigator = menu_state.choice;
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
            switch (menu_state.step) {
            case 1:
                if (!menu_state.silent) {
                    load_animation(menu_state.choice, menu_state.frame++);
                    if (menu_state.frame == 12)
                        if (menu_state.time > 3)
                            menu_state.frame = 1;
                        else
                            menu_state.frame = 9;
                } else if (menu_state.frame != 1 && menu_state.frame != 9) {
                    load_animation(menu_state.choice, menu_state.frame++);
                    if (menu_state.frame == 12)
                        menu_state.frame = 1;
                }
                if (menu_state.step > 0 && !(--menu_state.time)) {
                    menu_state.part++;
                    menu_state.silent ^= 1;
                    menu_state.time = times[menu_state.choice][menu_state.part];
                    if (!menu_state.time)
                        menu_state.step++;
                }
                break;
            case 2:
                if (menu_state.silent)
                    if (menu_state.frame == 12)
                        select_result = 1;
                    else
                        load_animation(menu_state.choice, menu_state.frame++);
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
