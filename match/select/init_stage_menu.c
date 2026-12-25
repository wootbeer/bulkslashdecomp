/* by itself: its declarations differ from the others' */
#include "menu.h"
extern SelectMenu menu_state;
extern StageGroup stage_groups[];
extern u8 VDP2_VRAM[];
extern s32 animation_data;
extern s32 animation_to;

extern s16 briefing_time;
extern s32 VDP2_SCXIN0;
extern s32 VDP2_SCYIN0;
extern s32 VDP2_SCXIN1;
extern s32 VDP2_SCYIN1;
extern s16 navigator;
extern s16 select_result;
extern s16 stage;
extern u8 stage_cleared[];
extern u16 stages_cleared;
extern s32 clear_screens();
extern s32 color_fade_task();
extern s32 load_animation();
extern s32 new_part();
extern s32 put_picture_row();
extern s32 send_palettes();
extern void slBack1ColSet();
extern s32 slCalcPoint();
extern void slCharNbg0();
extern void slCharNbg1();
extern void slColRate();
extern void slColorCalc();
extern void slColorCalcOn();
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
extern void slSetScrTVMode();
extern void slSpriteCCalcCond();
extern void slSpriteCCalcNum();
extern void slSpriteColMode();
extern void slSpriteType();
extern void slSynch();
extern void slTVOff();
extern void slVRAMMode();
extern void slZdspLevel();
extern s32 start_animation();
extern s32 start_color_fade();
extern s32 voice_open();

void init_stage_menu(void)
{
    s16 group, last;
    Vector local;
    u8 local12[12];

    slTVOff();
    slSynch();
    clear_screens();
    slSetScrTVMode(0);
    slDynamicFrame(1);
    slVRAMMode(3);
    slCharNbg0(0, 0);
    slPageNbg0(VDP2_VRAM, 0, 0xC000);
    slMapNbg0(0x25E0E000, 0x25E0E000, 0x25E0E000, 0x25E0E000);
    slPlaneNbg0(0);
    slCharNbg1(16, 0);
    slPageNbg1(0x25E20000, 0, 0xC000);
    slMapNbg1(0x25E3E000, 0x25E3E000, 0x25E3E000, 0x25E3E000);
    slPlaneNbg1(0);
    slScrTransparent(0);
    slSpriteCCalcCond(0);
    slSpriteCCalcNum(3);
    slColorCalc(64);
    slColorCalcOn(64);
    slPriority(1, 2);
    slPriority(0, 1);
    slPriority(-7, 3);
    slPriority(-8, 4);
    slColRate(-7, 4);
    slColRate(-8, 8);
    slSpriteType(2);
    slSpriteColMode(1);
    slBack1ColSet(0x25E7FFFE, 0x8000);
    slPerspective(0x4000);
    slZdspLevel(1);
    slPushUnitMatrix();
    slRotY(-0x3000);
    slRotZ(-0x1000);
    slCalcPoint(0x10000, 0, 0, local12);
    slPopMatrix();
    slLight(local12);
    start_color_fade(1, 0, 0x1000, 2048, 0, 0);
    color_fade_task();
    send_palettes();
    VDP2_SCXIN0 = VDP2_SCYIN0 = VDP2_SCXIN1 = VDP2_SCYIN1 = 0;
    select_result = 0;
    local.x = 0;
    local.y = 0;
    local.z = 0x2000000;
    new_part(0, &local, 0, 0);
    new_part(1, &local, 0, 0);
    local.z = 0x1800000;
    menu_state.choice = new_part(2, &local, 0, 0);
    menu_state.wait = 64;
    menu_state.step = stages_cleared / 3;
    if (stage < 0)
        stage = 0;
    while (stage_cleared[stage]) {
        stage++;
        if (stage > stage_groups[menu_state.step].last)
            stage = stage_groups[menu_state.step].first;
    }
    menu_state.move = 1;
    animation_data = 0x28A000;
    animation_to = VDP2_VRAM;
    briefing_time = 3600;
    if (navigator >= 0) {
        voice_open("VCDM.DAT");
        put_picture_row(0x25E0E000, 28, 40, 0);
        start_animation(navigator);
        load_animation(navigator, 0);
        slScrAutoDisp(3);
        start_color_fade(1, navigator * 16, 0x1000, 16, 0, 0);
    } else
        slScrAutoDisp(0x10002);
}



