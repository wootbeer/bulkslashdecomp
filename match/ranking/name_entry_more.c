/* Name entry more */
#include "menu.h"

extern s16 navigator, VDP2_SCXN2, VDP2_SCYN2, VDP2_SCXN3, VDP2_SCYN3, ranking_result, ranking_time_left, menu_frames, new_ranking;
extern NameEntry menu_state;
extern u8 VDP2_VRAM[];
extern s32 VDP2_SCXIN0, VDP2_SCYIN0, VDP2_SCXIN1, VDP2_SCYIN1, best_score;
extern s32 clear_screens(), color_fade_task(), send_palettes(), slDynamicFrame(), slScrAutoDisp(), start_color_fade(), voice_open(), voice_play();
extern s32 find_place(), menu_frame(), soft_reset_asked(), start_color_offset_fade();
extern void new_part(), slBack1ColSet(), slCharNbg0(), slMapNbg0(), slPageNbg0(), slPerspective(), slPlaneNbg0(), slPriority();
extern void slScrTransparent(), slSetScrTVMode(), slSpriteColMode(), slSpriteType(), slSynch(), slTVOff(), slVRAMMode(), end_name_entry();
extern void name_entry_step(), slTVOn();

void init_name_entry(void)
{
    u8 place[12];

    slTVOff();
    slSynch();
    clear_screens();
    slSetScrTVMode(0);
    slDynamicFrame(1);
    slVRAMMode(3);
    slCharNbg0(16, 0);
    slPageNbg0(VDP2_VRAM, 512, 0xC000);
    slMapNbg0(0x25E12000, 0x25E12000, 0x25E12000, 0x25E12000);
    slPlaneNbg0(0);
    slScrTransparent(0);
    slPriority(1, 1);
    slPriority(-7, 2);
    slSpriteType(2);
    slSpriteColMode(1);
    slBack1ColSet(0x25E7FFFE, 0x8000);
    slPerspective(0x4000);
    start_color_fade(1, 0, 0x1000, 2048, 0, 0);
    color_fade_task();
    send_palettes();
    VDP2_SCXIN0 = (VDP2_SCYIN0 = (VDP2_SCXIN1 = (VDP2_SCYIN1 = 0)));
    VDP2_SCXN2 = (VDP2_SCYN2 = (VDP2_SCXN3 = (VDP2_SCYN3 = 0)));
    menu_state.at = 0;
    menu_state.letter = 0;
    *((s16 *)(&menu_state.name[0])) = 0;
    *((s16 *)(&menu_state.name[2])) = 0;
    menu_state.turning = 0;
    menu_state.move = 0;
    new_part(8, place, 0, 0);
    new_part(10, place, 0, 0);
    new_part(9, place, 0, 0);
    ranking_result = 0;
    ranking_time_left = 3600;
    if (navigator >= 0) {
        voice_open("VCDM.DAT");
        voice_play(navigator * 8 + 2, 0);
    }
    slScrAutoDisp(65);
}

void name_entry(void)
{
    Vector black = {-256, -256, -256};
    Vector normal = {0, 0, 0};
    Vector dark = {-80, -80, -80};

    if ((menu_state.place = find_place(best_score)) < 0)
        new_ranking = -1;
    else {
        init_name_entry();
        start_color_offset_fade(0, 65, 16, &black, &normal);
        slSynch();
        slTVOn();
        slSynch();
        while (!ranking_result) {
            if (menu_frames > 16)
                name_entry_step();
            menu_frame();
            if (soft_reset_asked())
                ranking_result = -1;
        }
        start_color_offset_fade(0, 65, 16, &normal, &black);
        end_name_entry();
    }
}
