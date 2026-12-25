/* by itself: its declarations differ from the others' */
#include "menu.h"
extern s32 animation_data;
extern s32 animation_to;
extern s16 briefing_letter;
extern s16 briefing_letter_count;
extern s16 briefing_wait;
extern s16 briefing_time;
extern s16 briefing_column;
extern s16 briefing_scroll;
extern s16 briefing_lines_left;
extern s16 briefing_row;
extern s32 VDP2_SCXIN0;
extern s32 VDP2_SCYIN0;
extern s32 VDP2_SCXIN1;
extern s32 VDP2_SCYIN1;
extern s16 navigator;
extern u8 navigators_cleared[];
extern u16 navigators_cleared_count;
extern s16 select_result;
extern s16 stage;
extern s32 clear_screens();
extern s32 color_fade_task();
extern s32 draw_kanji_text();
extern s32 fill_text();
extern s32 load_animation();
extern s32 new_part();
extern s32 put_picture_256();
extern s32 send_palettes();
extern s32 set_window_2();
extern void slBack1ColSet();
extern s32 slCalcPoint();
extern void slCharNbg0();
extern void slCharNbg1();
extern s32 slDynamicFrame();
extern void slLight();
extern void slMapNbg0();
extern void slMapNbg1();
extern void slPageNbg0();
extern void slPageNbg1();
extern void slPerspective();
extern void slPlaneNbg0();
extern void slPlaneNbg1();
extern s32 slPopMatrix();
extern void slPriority();
extern s32 slPushUnitMatrix();
extern void slRotY();
extern void slRotZ();
extern s32 slScrAutoDisp();
extern void slScrTransparent();
extern void slScrWindow0();
extern void slScrWindowMode();
extern void slSetAmbient();
extern void slSetFlatColor();
extern void slSetScrTVMode();
extern void slSpriteColMode();
extern void slSpriteType();
extern void slSynch();
extern void slTVOff();
extern void slVRAMMode();
extern void slZdspLevel();
extern s32 start_animation();
extern s32 start_color_fade();
extern SelectMenu menu_state;
extern s8 briefing_text_1[], briefing_text_2[], briefing_text_3[], briefing_text_4[], briefing_text_5[], briefing_text_6[], briefing_text_7[];
void init_briefing(void)
{
    Vector position, light;
    s16 places1[6][4] = {
        { 768, 0, 2560, 0 },
        { 6656, 0, 1536, 0 },
        { 1088, 0, 6976, 0 },
        { 6400, 0, 5888, 0 },
        { 6144, 0, 3584, 0 },
        { 3264, 0, 880, 5 }
    };
    s16 places2[6][4] = {
        { 1280, 0, 1280, 0 },
        { 6656, 0, 2048, 0 },
        { 4096, 0, 4096, 0 },
        { 6400, 0, 6400, 0 },
        { 1024, 0, 7168, 0 },
        { 7024, 0, 320, 5 }
    };
    s16 places3[2][4] = {
        { 1536, 0, 6560, 1 },
        { 1824, 0, 6816, 5 }
    };
    s16 places4[6][4] = {
        { 4480, 448, 4672, 3 },
        { 2816, 528, 5632, 3 },
        { 6144, 448, 5632, 3 },
        { 4480, 448, 6464, 3 },
        { 4224, 320, 1152, 2 },
        { 4096, 320, 512, 5 }
    };
    s16 places5[6][4] = {
        { 3392, 32, 3712, 4 },
        { 3360, 0, 3456, 5 },
        { 3680, 32, 3680, 4100 },
        { 4944, 24, 4096, 8196 },
        { 4736, 320, 3456, 12292 },
        { 3200, 32, 4224, 16388 }
    };
    s16 places6[5][4] = {
        { 768, 0, 384, 0 },
        { 2176, 0, 7040, 0 },
        { 7936, 0, 1024, 0 },
        { 7072, 0, 7680, 0 },
        { 512, 0, 7904, 5 }
    };
    s16 places7[2][4] = {
        { 4096, 320, 4096, 20480 },
        { 2560, 0, 5312, 5 }
    };
    u16 counts[7] = { 6, 6, 2, 6, 6, 5, 2 };
    s16 *places[7] = { places1, places2, places3, places4, places5, places6, places7 };
    s8 *texts[7] = { briefing_text_1, briefing_text_2, briefing_text_3, briefing_text_4, briefing_text_5, briefing_text_6, briefing_text_7 };
    s16 *place;
    s32 i;

    slTVOff();
    slSynch();
    clear_screens();
    slSetScrTVMode(0);
    slDynamicFrame(1);
    slVRAMMode(3);
    slCharNbg0(0, 0);
    slPageNbg0(0x25E70000, 256, 0xC000);
    slPlaneNbg0(0);
    slMapNbg0(0x25E7E000, 0x25E7E000, 0x25E7E000, 0x25E7E000);
    slCharNbg1(16, 0);
    slPageNbg1(0x25E10000, 256, 0xC000);
    slMapNbg1(0x25E1E000, 0x25E1E000, 0x25E1E000, 0x25E1E000);
    slPlaneNbg1(0);
    slScrTransparent(0);
    slScrAutoDisp(0x1C0043);
    slPriority(1, 5);
    slPriority(0, 4);
    slPriority(-7, 6);
    slPriority(-8, 7);
    slSpriteType(2);
    slSpriteColMode(1);
    slZdspLevel(1);
    slPerspective(0x4000);
    slPushUnitMatrix();
    slRotY(-0x2000);
    slRotZ(2048);
    slCalcPoint(0x10000, 0, 0, &light);
    slPopMatrix();
    slLight(&light);
    slSetAmbient(0x8000);
    slSetFlatColor(0xFFFF);
    start_color_fade(1, 0, 0x1000, 2048, 0, 0);
    color_fade_task();
    send_palettes();
    select_result = 0;
    briefing_time = 3600;
    slScrWindow0(16, 48, 176, 96);
    slScrWindowMode(1, 3);
    set_window_2(240, 48, 295, 95, 268, 72);
    new_part(9, &position, 0, 0);
    new_part(11, &position, 0, 0);
    new_part(10, &position, 0, 0);
    place = places[stage];
    for (i = 0; i < counts[stage]; i++) {
        position.x = *place++ << 16;
        position.y = *place++ << 16;
        position.z = *place++ << 16;
        new_part(12, &position, (u16)*place++, 0);
    }
    new_part(8, &position, 0, 0);
    menu_state.part = 0;
    menu_state.silent = 0;
    menu_state.time = 0;
    menu_state.frame = 0;
    menu_state.typing = 0;
    menu_state.briefing_frame = 0;
    menu_state.briefing_wait = 32;
    place = 0x25E7DFE0;
    for (i = 0; i <= 31; i++) {
        *place = 0;
        place++;
    }
    fill_text(0x25E7E000, 64, 64, 3839);
    VDP2_SCXIN0 = VDP2_SCYIN0 = VDP2_SCXIN1 = VDP2_SCYIN1 = 0;
    slBack1ColSet(0x25E7FFFE, 0x8000);
    briefing_wait = 0;
    briefing_column = briefing_row = briefing_letter = briefing_scroll = 0;
    briefing_lines_left = 3;
    briefing_letter_count = draw_kanji_text(texts[stage], 0x25E70000);
    menu_state.step = 4;
    animation_data = 0x2AA000;
    animation_to = 0x25E1D000;
    put_picture_256(0x25E1E32E, 6, 5, 0x7E80);
    start_animation(0);
    load_animation(0, 0);
    menu_state.type_color = 0;
    if (navigator != stage && !navigators_cleared[stage] && (stage != 6 || navigators_cleared_count == 6))
        menu_state.type_color = draw_kanji_text(briefing_letter_count * 2 + texts[stage] + 1, briefing_letter_count * 128 + 0x25E70000);
}



