/* Ranking */
#include "menu.h"

typedef struct { s32 score; s8 stage; u8 navigator; s8 name[4]; } RankingU;
extern u8 textures[];
extern s8 SynchConst;
extern s32 texture_list, VDP2_SCXIN0, VDP2_SCYIN0, VDP2_SCXIN1, VDP2_SCYIN1;
extern s16 demo, next_program, ranking_result, saved_words[], VDP2_SCYN2, VDP2_SCXN3, VDP2_SCYN3, new_ranking, ranking_time_left;
extern s16 menu_frames_left, menu_pad_new, VDP2_WCTLA;
extern u16 stages_cleared, VDP2_SCXN2;
extern RankingU rankings[];
extern RankingMenu menu_state;
extern void ranking_loop(), draw_ranking(), read_section_again(), slBack1ColSet(), slCharNbg0(), slCharNbg1(), slCharNbg2(), slColRate();
extern void slColorCalc(), slColorCalcOn(), slInitSynch(), slMapNbg0(), slMapNbg1(), slMapNbg2(), slPageNbg0(), slPageNbg1(), slPageNbg2();
extern void slPlaneNbg0(), slPlaneNbg1(), slPlaneNbg2(), slPriority(), slScrTransparent(), slScrWindow0(), slScrWindowMode(), slSetScrTVMode();
extern void slSynch(), slTVOff(), slVRAMMode(), draw_ranking_line(), slTVOn();
extern s32 name_entry(), show_ranking(), show_result(), sound_reset_requests(), clear_screens(), close_stage(), color_fade_task(), load_overlay();
extern s32 send_palettes(), slDynamicFrame(), slScrAutoDisp(), start_color_fade(), read_menu_pad(), start_color_offset_fade(), menu_frame();
extern s32 backup_init(), save_failed(), save_game(), soft_reset_asked();

void ranking_main(void)
{
    ranking_loop();
}

void ranking_loop(void)
{
    texture_list = textures;
    SynchConst = 1;
    sound_reset_requests();
    if (!demo)
        if (stages_cleared == 7) {
            show_result();
            if (ranking_result > 0) {
                name_entry();
                if (ranking_result > 0)
                    show_ranking();
            }
        } else {
            name_entry();
            if (ranking_result > 0)
                show_ranking();
        }
    else
        show_ranking();
    if (ranking_result < 0) {
        next_program = -1;
        return;
    }
    next_program = 0;
}

void init_ranking(void)
{
    s16 *to;
    s32 i, picture;

    slTVOff();
    slSynch();
    clear_screens();
    slScrAutoDisp(0x1F0000);
    slInitSynch();
    slSetScrTVMode(24);
    slDynamicFrame(1);
    slVRAMMode(1);
    slCharNbg0(16, 0);
    slPageNbg0(0x25E40000, 0, 0);
    slPlaneNbg0(1);
    slMapNbg0(0x25E38000, 0x25E38000, 0x25E38000, 0x25E38000);
    slCharNbg1(0, 0);
    slPageNbg1(0x25E14000, 0, 0xC000);
    slPlaneNbg1(3);
    slMapNbg1(0x25E20000, 0x25E20000, 0x25E20000, 0x25E20000);
    slScrWindow0(0, 128, 640, 400);
    slScrWindowMode(0, 3);
    slCharNbg2(0, 0);
    slPageNbg2(0x25E14000, 0, 0xC000);
    slPlaneNbg2(1);
    slMapNbg2(0x25E1C000, 0x25E1C000, 0x25E1C000, 0x25E1C000);
    slScrTransparent(0);
    slColorCalc(2);
    slColorCalcOn(2);
    slColRate(0, 2);
    slPriority(0, 2);
    slPriority(3, 3);
    slPriority(1, 1);
    slBack1ColSet(0x25E7FFFE, 0x8000);
    to = 0x25E20000;
    for (i = 0; i <= 0x3FFF; i++) {
        *to = 2560;
        to++;
    }
    to = 0x25E1C000;
    for (i = 0; i <= 0x1FFF; i++) {
        *to = 2560;
        to++;
    }
    start_color_fade(1, 0, 0x1000, 2048, 0, 0);
    picture = -1;
    if (rankings[0].navigator <= 6)
        for (i = 0; i <= 2; i++) {
            if (saved_words[rankings[0].navigator * 3 + i])
                picture = i;
        }
    if (picture >= 0) {
        slScrAutoDisp(0x70000);
        slSynch();
        load_overlay("BVD.BIN", -1);
        read_section_again((rankings[0].navigator * 3 + picture) * 3);
        read_section_again((rankings[0].navigator * 3 + picture) * 3 + 1);
        read_section_again((rankings[0].navigator * 3 + picture) * 3 + 2);
    } else {
        slScrAutoDisp(0x70000);
        slSynch();
        load_overlay("BVD.BIN", -1);
        read_section_again(63);
        read_section_again(64);
        read_section_again(65);
    }
    close_stage();
    start_color_fade(1, 3072, 0x1200, 256, 0, 0);
    color_fade_task();
    send_palettes();
    VDP2_SCXIN0 = (VDP2_SCYIN0 = (VDP2_SCXIN1 = (VDP2_SCYIN1 = 0)));
    VDP2_SCXN2 = (VDP2_SCYN2 = (VDP2_SCXN3 = (VDP2_SCYN3 = 0)));
    VDP2_SCXIN1 = -0x400000;
    VDP2_SCYIN1 = 0x1400000;
    VDP2_SCXN2 = 0xFFC0;
    draw_ranking();
    if (new_ranking >= 0) {
        start_color_fade(4, 33, 0x1021, 15, 0xFFFF, 12);
        start_color_fade(4, 49, 0x1031, 15, 0xFFFF, 12);
    }
    menu_state.choice = 448;
    menu_state.before = 64;
    ranking_result = 0;
    ranking_time_left = 720;
    slScrAutoDisp(7);
}

void draw_ranking_digit(s32 digit, s16 *where, u16 color)
{
    s32 value;

    value = ((digit + 1 >> 3) * 48 + ((digit + 1) & 7) * 2) | (color | 2560);
    *where = value;
    where[1] = value + 1;
    where[64] = value + 16;
    where[65] = value + 17;
    where[128] = value + 32;
    where[129] = value + 33;
}

void draw_ranking_letter(s32 letter, s16 *where, u16 color)
{
    s32 value;

    value = ((letter - 65 >> 3) * 48 + ((letter - 65) & 7) * 2 + 96) | (color | 2560);
    *where = value;
    where[1] = value + 1;
    where[64] = value + 16;
    where[65] = value + 17;
    where[128] = value + 32;
    where[129] = value + 33;
}

void draw_ranking_text(s8 *text, s32 where, u16 color)
{
    s8 value;

    while (*text) {
        value = *text;
        text++;
        if (value != 32)
            draw_ranking_letter(value, where, color);
        where += 4;
    }
}

void draw_ranking(void)
{
    u8 value2[18] = "THE BEST SLASHERS";
    u8 value3[30] = "RANK  SCORE   STAGE MISS NAME";
    s32 i, value;

    draw_ranking_text(value2, 0x25E1C220, 0x1000);
    draw_ranking_text(value3, 0x25E1C508, 0);
    for (i = 0; i <= 9; i++) {
        if (new_ranking >= 0)
            if (new_ranking == i)
                value = 0x2000;
            else
                value = 0;
        else
            value = 0;
        draw_ranking_line((s8)i, i * 640 + 0x25E2000A, value);
    }
}

void ranking_step(void)
{
    Vector value = {-256, -256, -256};
    Vector value2 = {0, 0, 0};
    Vector value3 = {-80, -80, -80};

    if (menu_frames_left) {
        if (!(--menu_frames_left))
            start_color_offset_fade(0, 1, 16, &value2, &value3);
    } else {
        read_menu_pad();
        if (!(menu_pad_new & 2048))
            ranking_result = -1;
    }
    if (menu_state.choice) {
        VDP2_SCYIN1 -= 0x10000;
        menu_state.choice--;
    }
}

void end_ranking(void)
{
    s32 i;

    i = 0;
    do {
        i++;
        menu_frame();
    } while (i <= 31);
    new_ranking = -1;
    VDP2_WCTLA = 0;
}

s32 show_ranking(void)
{
    Vector value = {-256, -256, -256};
    Vector value2 = {0, 0, 0};
    Vector value3 = {-80, -80, -80};

    if (demo)
        goto L_6026A34;
    backup_init();
    slSynch();
    slSynch();
    slSynch();
    slSynch();
    if (save_game()) {
        save_failed();
        if (ranking_result >= 0) {
L_6026A34:
            init_ranking();
            start_color_offset_fade(0, 7, 16, &value, &value2);
            slSynch();
            slTVOn();
            slSynch();
            while (!ranking_result) {
                ranking_step();
                if (!(--ranking_time_left))
                    ranking_result = 1;
                menu_frame();
                if (soft_reset_asked())
                    ranking_result = -1;
            }
            start_color_offset_fade(0, 7, 16, &value2, &value);
            end_ranking();
        }
    } else
        goto L_6026A34;
}
