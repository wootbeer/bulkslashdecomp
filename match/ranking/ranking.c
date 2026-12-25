/* Ranking */
#include "menu.h"

extern u8 data_060B0000[];
extern s8 data_060FFC12;
extern s32 data_060FFC3C, data_060FFD44;
extern s16 demo, next_program, ranking_result, new_ranking, data_06014F7E, menu_pad_new, data_060FFD90, ranking_time_left;
extern u16 stages_cleared;
extern s32 name_entry(), show_ranking(), show_result(), sound_reset_requests(), read_menu_pad(), start_color_offset_fade(), menu_frame();
extern s32 backup_init(), save_failed(), save_game(), soft_reset_asked();
extern void draw_ranking_line(), free(), init_ranking(), slSynch(), slTVOn();

void ranking_loop(void)
{
    data_060FFC3C = data_060B0000;
    data_060FFC12 = 1;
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

    if (data_06014F7E) {
        if (!(--data_06014F7E))
            start_color_offset_fade(0, 1, 16, &value2, &value3);
    } else {
        read_menu_pad();
        if (!(menu_pad_new & 2048))
            ranking_result = -1;
    }
    if (*((s16 *)free)) {
        data_060FFD44 -= 0x10000;
        (*((s16 *)free))--;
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
    data_060FFD90 = 0;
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
