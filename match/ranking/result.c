/* Result */
#include "menu.h"

typedef struct { s16 step, frames, wait, rank; } Result;
extern u8 VDP2_VRAM[];
extern s32 VDP2_SCXIN0, VDP2_SCYIN0, best_score;
extern s16 ranking_result, ranking_time_left, menu_frames;
extern RankingMenu menu_state;
extern s32 clear_screens(), color_fade_task(), send_palettes(), slScrAutoDisp(), start_color_fade(), slLocate(), sound_play(), menu_frame();
extern s32 show_prize(), soft_reset_asked(), start_color_offset_fade();
extern void draw_result_frame(), slBack1ColSet(), slCharNbg0(), slMapNbg0(), slPageNbg0(), slPlaneNbg0(), slScrTransparent(), slSetScrTVMode();
extern void slSynch(), slTVOff(), slVRAMMode(), slTVOn();

void init_result(void)
{
    s16 *p;
    s32 i;

    slTVOff();
    slSynch();
    clear_screens();
    slSetScrTVMode(0);
    slVRAMMode(3);
    slCharNbg0(0, 0);
    slPageNbg0(VDP2_VRAM, 1024, 0xC000);
    p = 0x25E20000;
    slMapNbg0(0x25E20000, 0x25E20000, 0x25E20000, 0x25E20000);
    slPlaneNbg0(0);
    slScrTransparent(0);
    slBack1ColSet(0x25E7FFFE, 0x8000);
    start_color_fade(1, 0, 0x1000, 2048, 0, 0);
    color_fade_task();
    send_palettes();
    for (i = 0; i <= 0x1FFF; i++) {
        *p = 3327;
        p++;
    }
    VDP2_SCXIN0 = (VDP2_SCYIN0 = 0);
    ranking_result = 0;
    ranking_time_left = 3600;
    menu_state.choice = 0;
    menu_state.before = 128;
    menu_state.unknown_6 = 0;
    draw_result_frame();
    slScrAutoDisp(1);
}

void draw_result_frame(void)
{
    u16 frame[19 * 12] = {0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0x6A, 0, 0, 0, 0, 0, 0, 0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0x7A, 0x3044, 0x3045, 0x3046, 0x3046, 0x3047, 0x3048, 0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC4, 0xC5, 0x30CC, 0x30CD, 0x30CE, 0x30CF, 0x3058, 0, 0, 0, 0, 0, 0, 0x3054, 0x30CC, 0x30CD, 0x30CE, 0x30CF, 0x3058, 0, 0, 0, 0, 0, 0, 0x3054, 0x30CC, 0x30CD, 0x30CE, 0x30CF, 0x3058, 0x10A0, 0x10A1, 0x10A2, 0x10A3, 0x10A4, 0x1069, 0x3054, 0x30CC, 0x30CD, 0x30CE, 0x30CF, 0x3058, 0x10B0, 0x10B1, 0x10B2, 0x10B3, 0x10B4, 0x1079, 0x3054, 0x30CC, 0x30CD, 0x30CE, 0x30CF, 0x3058, 0x10C0, 0x10C1, 0x10C2, 0x10C3, 0x10C4, 0x10C4, 0x10C5, 0x30CC, 0x30CD, 0x30CE, 0x30CF, 0x3058, 0, 0, 0, 0, 0, 0, 0x3054, 0x30CC, 0x30CD, 0x30CE, 0x30CF, 0x3058, 0, 0, 0, 0, 0, 0, 0x3054, 0x30CC, 0x30CD, 0x30CE, 0x30CF, 0x3058, 0x20A0, 0x20A1, 0x20A2, 0x20A3, 0x20A4, 0x204B, 0x3054, 0x30CC, 0x30CD, 0x30CE, 0x30CF, 0x3058, 0x20B0, 0x20B1, 0x20B2, 0x20B3, 0x20B4, 0x205B, 0x3054, 0x30CC, 0x30CD, 0x30CE, 0x30CF, 0x3058, 0x20C0, 0x20C1, 0x20C2, 0x20C3, 0x20C4, 0x20C4, 0x20C5, 0x30CC, 0x30CD, 0x30CE, 0x30CF, 0x3058, 0, 0, 0, 0, 0, 0, 0x3054, 0x30CC, 0x30CD, 0x30CE, 0x30CF, 0x3058, 0, 0, 0, 0, 0, 0, 0x3054, 0x30CC, 0x30CD, 0x30CE, 0x30CF, 0x3058, 0, 0, 0, 0, 0, 0, 0x3054, 0x30CC, 0x30CD, 0x30CE, 0x30CF, 0x3058, 0, 0, 0, 0, 0, 0, 0x3054, 0x30CC, 0x30CD, 0x30CE, 0x30CF, 0x3058, 0, 0, 0, 0, 0, 0, 0x3054, 0x30CC, 0x30CD, 0x30CE, 0x30CF, 0x3058, 0, 0, 0, 0, 0, 0, 0x3064, 0x3065, 0x3066, 0x3066, 0x3067, 0x3068};
    s16 *where;
    s16 at, x, y;

    at = 0;
    for (y = 0; y <= 18; y++) {
        for (x = 0; x <= 11; x++) {
            where = slLocate((u16)(x + 27), (u16)(y + 7));
            if (frame[at])
                *where = frame[at++] + 0xC00;
            else
                at++;
        }
    }
    for (y = 0; y <= 1; y++) {
        for (x = 0; x <= 9; x++) {
            where = slLocate((u16)(x + 14), (u16)(y + 3));
            *where = (s16)(x + 0x2C80) + y * 16;
        }
    }
}

void draw_result_digit(s32 digit, s16 *where)
{
    u16 value;

    value = digit / 8 * 64 + digit % 8 * 2 + 0xC00;
    *where = value;
    where[1] = value + 1;
    where[64] = value + 16;
    where[65] = value + 17;
    where[128] = value + 32;
    where[129] = value + 33;
    where[192] = value + 48;
    where[193] = value + 49;
}

void draw_result_score(s32 points, s32 where)
{
    s32 powers[7] = {10000000, 1000000, 100000, 10000, 1000, 100, 10};
    s32 started;
    s16 i, digit;

    started = 0;
    for (i = 0; i <= 6; i++) {
        digit = (u32)points / powers[i];
        if (digit && !started)
            started = 1;
        if (started)
            draw_result_digit(digit, where);
        points -= digit * powers[i];
        where += 4;
    }
    draw_result_digit(points, where);
    where += 4;
    draw_result_digit(0, where);
}

s32 draw_result_letter(s32 letter, s16 *where, s32 color)
{
    u16 value;

    value = (letter % 5 * 3 + 3328 + letter / 5 * 48) | color;
    *where = value;
    where[1] = value + 1;
    where[2] = value + 2;
    where[64] = value + 16;
    where[65] = value + 17;
    where[66] = value + 18;
    where[128] = value + 32;
    where[129] = value + 33;
    where[130] = value + 34;
}

void draw_result_rank(s16 rank)
{
    s8 word[5] = {0, 1, 1, 2, 3};
    s8 word2[10] = {5, 1, 6, 2, 7, 8, 9, 10, 11, 3};
    s8 word3[10] = {7, 12, 13, 7, 11, 11, 7, 6, 14, 3};
    s8 *words[3] = {word, word2, word3};
    u8 lengths[3] = {5, 10, 10};
    u8 *letters;
    s16 i, at;

    letters = words[rank];
    at = 0;
    for (i = 0; i < lengths[rank]; i++)
        draw_result_letter(letters[at++], slLocate((u16)(i * 3 + 2 + (10 - lengths[rank]) / 2 * 3), 22), (u16)(2 - rank << 12));
}

void draw_result_gauge(u32 points)
{
    s16 *where;
    s16 length, i;

    if (points > 300000)
        points = 300000;
    length = points / 3000 * 128 / 100;
    where = slLocate(34, 24);
    for (i = 0; i < (s16)(length / 8); i++) {
        *where = 0x3C4C;
        where[1] = 0x3C4D;
        where[2] = 0x3C4E;
        where[3] = 0x3C4F;
        where -= 64;
    }
    length %= 8;
    if (length) {
        length = 0x3CCC - (s16)(length % 8) * 16;
        *where = length;
        where[1] = length + 1;
        where[2] = length + 2;
        where[3] = length + 3;
    }
}

void result_step(void)
{
    s32 points;

    if (menu_frames & 1)
        return;
    switch ((*((Result *)(&menu_state))).step) {
    case 0:
        points = (u32)(best_score * (128 - (*((Result *)(&menu_state))).frames)) >> 7;
        draw_result_gauge(points);
        draw_result_score(points, slLocate(8, 8));
        sound_play(0);
        if (--(*((Result *)(&menu_state))).frames < 0) {
            (*((Result *)(&menu_state))).step++;
            (*((Result *)(&menu_state))).frames = 32;
            (*((Result *)(&menu_state))).wait = 32;
            (*((Result *)(&menu_state))).rank = (u32)best_score / 100000;
            if ((*((Result *)(&menu_state))).rank > 3)
                (*((Result *)(&menu_state))).rank = 3;
        }
        break;
    case 1:
        if ((*((Result *)(&menu_state))).rank && (*((Result *)(&menu_state))).frames) {
            if (!(--(*((Result *)(&menu_state))).frames)) {
                draw_result_rank((s16)((*((Result *)(&menu_state))).rank - 1));
                sound_play(24);
            }
        } else if (!(--(*((Result *)(&menu_state))).wait))
            ranking_result = 1;
        break;
    }
}

void end_result(void)
{
    s32 i;

    for (i = 0; i < 32; i++)
        menu_frame();
}

void show_result(void)
{
    Vector value = {-256, -256, -256};
    Vector value2 = {0, 0, 0};
    Vector value3 = {-80, -80, -80};

    init_result();
    start_color_offset_fade(0, 1, 16, &value, &value2);
    slSynch();
    slTVOn();
    slSynch();
    while (!ranking_result) {
        if (menu_frames > 16)
            result_step();
        menu_frame();
        if (soft_reset_asked())
            ranking_result = -1;
    }
    start_color_offset_fade(0, 1, 16, &value2, &value);
    end_result();
    if (ranking_result > 0)
        show_prize();
}

void put_kanji(u16 number, s16 *where)
{
    u16 value;

    value = number * 4;
    *where = value;
    where[1] = value + 1;
    where[64] = value + 2;
    where[65] = value + 3;
}
