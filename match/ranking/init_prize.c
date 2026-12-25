/* by itself: its declarations differ from the others' */
#include "menu.h"
extern s16 navigator, saved_words[];
extern RankingMenu menu_state;
extern s32 best_score;
extern s16 saved_words[21];

extern s32 VDP2_SCXIN0;
extern s32 VDP2_SCYIN0;
extern s16 ranking_result;
extern s32 clear_screens();
extern s32 close_stage();
extern s32 color_fade_task();
extern s32 load_overlay();
extern void read_section_again();
extern s32 send_palettes();
extern void slBack1ColSet();
extern void slCharNbg0();
extern s32 slDynamicFrame();
extern void slMapNbg0();
extern void slPageNbg0();
extern void slPlaneNbg0();
extern s32 slScrAutoDisp();
extern void slScrMosSize();
extern void slScrMosaicOn();
extern void slScrTransparent();
extern void slSetScrTVMode();
extern void slSynch();
extern void slTVOff();
extern void slVRAMMode();
extern s32 start_color_fade();

void init_prize(void)
{
    s32 picture;

    slTVOff();
    slSynch();
    clear_screens();
    slSetScrTVMode(24);
    slDynamicFrame(1);
    slVRAMMode(1);
    slCharNbg0(16, 0);
    slPageNbg0(0x25E40000, 0, 0);
    slPlaneNbg0(1);
    slMapNbg0(0x25E38000, 0x25E38000, 0x25E38000, 0x25E38000);
    slScrTransparent(0);
    slScrMosaicOn(1);
    slScrMosSize(16, 16);
    slBack1ColSet(0x25E7FFFE, 0x8000);
    picture = (u32)best_score / 100000 - 1;
    if (picture > 2)
        picture = 2;
    if (navigator >= 0) {
        slScrAutoDisp(0x10000);
        slSynch();
        load_overlay("BVD.BIN", -1);
        read_section_again((navigator * 3 + picture) * 3);
        read_section_again((navigator * 3 + picture) * 3 + 1);
        read_section_again((navigator * 3 + picture) * 3 + 2);
        close_stage();
        saved_words[navigator * 3 + picture] = 1;
    } else {
        slScrAutoDisp(0x10000);
        slSynch();
        load_overlay("BVD.BIN", -1);
        read_section_again(63);
        read_section_again(64);
        read_section_again(65);
        close_stage();
        saved_words[21] = 1;
    }
    start_color_fade(1, 3072, 0x1200, 256, 0, 0);
    color_fade_task();
    send_palettes();
    VDP2_SCXIN0 = VDP2_SCYIN0 = 0;
    menu_state.choice = 16;
    ranking_result = 0;
    slScrAutoDisp(1);
}



