/* Navigator menu */
#include "menu.h"

extern s32 animation_data, animation_size, animation_to, VDP2_SCXIN0, VDP2_SCYIN0, VDP2_SCXIN1, VDP2_SCYIN1;
extern s16 animation_frames_left, menu_item, briefing_time, VDP2_SCXN2, VDP2_SCYN2, navigator, select_result;
extern u8 navigators_cleared[];
extern s32 clear_screens(), color_fade_task(), fill_text(), new_part(), put_picture_256(), send_palettes(), slDynamicFrame(), slScrAutoDisp();
extern s32 start_color_fade(), voice_open(), voice_close(), soft_reset_asked(), stage_menu(), start_color_offset_fade();
extern void menu_state(), load_animation(), slBack1ColSet(), slCharNbg0(), slCharNbg1(), slCharNbg2(), slColRate(), slColorCalc();
extern void slColorCalcOn(), slMapNbg0(), slMapNbg1(), slMapNbg2(), slPageNbg0(), slPageNbg1(), slPageNbg2(), slPlaneNbg0(), slPlaneNbg1();
extern void slPlaneNbg2(), slPriority(), slScrTransparent(), slSetScrTVMode(), slSpriteCCalcCond(), slSpriteCCalcNum(), slSpriteColMode();
extern void slSpriteType(), slSynch(), slTVOff(), slVRAMMode(), menu_frame(), navigator_menu_step(), slTVOn();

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

s32 next_cleared_navigator(number, value)
    s16 number;
    s16 value;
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
    s32 i, navigators_cleared2, menu_state_now;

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
    *((s16 *)menu_state) = 0;
    *((s16 *)((u8 *)menu_state + 4)) = 7;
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
    menu_state_now = (u8 *)menu_state;
    *((s16 *)(menu_state_now + 12)) = 0;
    animation_data = 0x270000;
    animation_to = 0x25E60000;
    briefing_time = 3600;
    put_picture_256(635888290, 20, 20, 0x4000);
    start_animation(*((s16 *)((u8 *)menu_state + 4)));
    load_animation(*((s16 *)((u8 *)menu_state + 4)), *((s16 *)((u8 *)menu_state + 12)));
    start_color_fade(1, *((s16 *)((u8 *)menu_state + 4)) * 64 + 1024, 0x1400, 64, 0, 0);
    voice_open("VCDM.DAT");
    slScrAutoDisp(0x180007);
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
