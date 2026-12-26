/* Prize more */
#include "menu.h"

typedef struct { s16 choice, before; } Menu;
extern s16 navigator, saved_words[21], ranking_result;
extern Menu menu_state;
extern s32 best_score, VDP2_SCXIN0, VDP2_SCYIN0;
extern u8 bvd_file_name[];
extern s32 clear_screens(), close_stage(), color_fade_task(), load_overlay(), send_palettes(), slDynamicFrame(), slScrAutoDisp();
extern s32 start_color_fade();
extern void read_section_again(), slBack1ColSet(), slCharNbg0(), slMapNbg0(), slPageNbg0(), slPlaneNbg0(), slScrMosSize(), slScrMosaicOn();
extern void slScrTransparent(), slSetScrTVMode(), slSynch(), slTVOff(), slVRAMMode();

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
        load_overlay(bvd_file_name, -1);
        read_section_again((navigator * 3 + picture) * 3);
        read_section_again((navigator * 3 + picture) * 3 + 1);
        read_section_again((navigator * 3 + picture) * 3 + 2);
        close_stage();
        saved_words[navigator * 3 + picture] = 1;
    } else {
        slScrAutoDisp(0x10000);
        slSynch();
        load_overlay(bvd_file_name, -1);
        read_section_again(63);
        read_section_again(64);
        read_section_again(65);
        close_stage();
        saved_words[21] = 1;
    }
    start_color_fade(1, 3072, 0x1200, 256, 0, 0);
    color_fade_task();
    send_palettes();
    VDP2_SCXIN0 = (VDP2_SCYIN0 = 0);
    menu_state.choice = 16;
    ranking_result = 0;
    slScrAutoDisp(1);
}
