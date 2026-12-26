/* Name entry */
#include "menu.h"

extern s16 navigator, VDP2_SCXN2, VDP2_SCYN2, VDP2_SCXN3, VDP2_SCYN3, ranking_result, ranking_time_left, menu_frames, menu_pad_new, new_ranking;
extern NameEntry menu_state;
extern u8 VDP2_VRAM[];
extern s32 VDP2_SCXIN0, VDP2_SCYIN0, VDP2_SCXIN1, VDP2_SCYIN1, best_score;
extern Ranking rankings[10];
extern s32 clear_screens(), color_fade_task(), send_palettes(), slDynamicFrame(), slScrAutoDisp(), start_color_fade(), voice_open(), voice_play();
extern s32 add_to_ranking(), read_menu_pad(), sound_play(), menu_frame(), voice_close(), voice_frames_left(), soft_reset_asked();
extern s32 start_color_offset_fade();
extern void new_part(), slBack1ColSet(), slCharNbg0(), slMapNbg0(), slPageNbg0(), slPerspective(), slPlaneNbg0(), slPriority();
extern void slScrTransparent(), slSetScrTVMode(), slSpriteColMode(), slSpriteType(), slSynch(), slTVOff(), slVRAMMode(), slTVOn();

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

s32 find_place(s32 score2)
{
    s32 result, i;

    result = -1;
    for (i = 0; i <= 9; i++) {
        if ((u32)rankings[i].score <= score2)
            result = i;
        else
            continue;
        break;
    }
    return result;
}

void check_name(s8 *name)
{
    s8 bad[4][4] = {{0, 0, 0, 0}, {'A', 'A', 'A', 0}, {'S', 'E', 'X', 0}, {'A', 'H', 'O', 0}};
    s8 better[4][4] = {{'C', 'A', 'P', 0}, {'C', 'A', 'P', 0}, {'S', 'O', 'X', 0}, {'Y', 'O', 'U', 0}};
    s32 found, i, j, differs;

    found = -1;
    for (i = 0; i <= 3; i++) {
        differs = 0;
        for (j = 0; j <= 2; j++) {
            if (name[j] != bad[i][j])
                differs = 1;
        }
        if (!differs) {
            for (j = 0; j <= 2; j++)
                name[j] = better[i][j];
            found = i;
            break;
        }
    }
    if (navigator >= 0)
        if (found < 0)
            voice_play(navigator * 8 + 3, 0);
        else if (found > 1)
            voice_play(navigator * 8 + 4, 0);
        else
            voice_play(navigator * 8 + 5, 0);
}

void name_entry_step(void)
{
    u8 *name = menu_state.name;
    u16 pad;

    if (!(menu_frames & 1)) {
        pad = read_menu_pad();
        menu_state.move = 0;
        if (!((pad >> 14) & 1))
            menu_state.move = -1;
        if (!(pad >> 15))
            menu_state.move = 1;
        if (1536 != (menu_pad_new & 1536) && !menu_state.turning) {
            switch (menu_state.letter) {
            case 38:
                if (menu_state.at) {
                    menu_state.at--;
                    menu_state.letter = name[menu_state.at] - 'A';
                    name[menu_state.at] = 0;
                }
                break;
            case 39:
                name[menu_state.at] = 0;
                check_name(name);
                add_to_ranking((u16)menu_state.place, best_score, name);
                ranking_result = 1;
                break;
            default:
                name[menu_state.at] = menu_state.letter + 'A';
                menu_state.at++;
                if (menu_state.at == 3)
                    menu_state.letter = 39;
                break;
            }
            sound_play(1);
        }
        if (!(--ranking_time_left)) {
            check_name(name);
            add_to_ranking((u16)menu_state.place, best_score, name);
            ranking_result = 1;
        }
    }
}

void end_name_entry(void)
{
    s32 i;

    if (navigator >= 0) {
        for (;;) {
            if (!voice_frames_left())
                break;
            menu_frame();
        }
        voice_close();
    }
    i = 0;
    do {
        i++;
        menu_frame();
    } while (i <= 31);
    best_score = 0;
    navigator = -1;
    new_ranking = (*((RankingMenu *)(&menu_state))).choice;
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
