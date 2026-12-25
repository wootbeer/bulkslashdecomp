/* Panels */
#include "stage.h"

extern s32 score, time_left;
extern u8 data_060B6700[], data_060B5000[], data_060B4700[];
extern s16 data_0605C9C8, player_energy;
extern s8 data_06023627;
extern Player player;
extern u16 data_0605EFAC, energy_shown;
extern s32 slTransferEntry(), fill_text(), put_picture(), put_picture_256(), slLocate();
extern void slDMAXCopy();

s32 text_locate(s32 column, s32 row)
{
    return &text_screen[(column & 63) + (row & 31) * 64];
}

void send_text_screen(void)
{
    slTransferEntry(text_screen, 635944960, 0x1000);
}

void draw_panel_frame(void)
{
    s16 *p;
    s32 i;

    p = 0x25E7D000;
    for (i = 0; i <= 127; i++) {
        *p = 192;
        p++;
    }
    p = 0x25E7DD00;
    for (i = 0; i <= 127; i++) {
        *p = 192;
        p++;
    }
    p = 0x25E7D204;
    *p = 193;
    p++;
    for (i = 0; i <= 25; i++) {
        *p = 194;
        p++;
    }
    *p = 208;
    p++;
    for (i = 0; i <= 6; i++) {
        *p = 209;
        p++;
    }
    *p = 195;
    p = 0x25E7D280;
    for (i = 0; i <= 17; i++) {
        p[2] = 196;
        p[37] = 197;
        p += 64;
    }
    p = 0x25E7DB84;
    *p = 198;
    p++;
    for (i = 0; i <= 6; i++) {
        *p = 210;
        p++;
    }
    *p = 211;
    p++;
    for (i = 0; i <= 25; i++) {
        *p = 199;
        p++;
    }
    *p = 200;
    p = 0x25E7DC04;
    for (i = 0; i <= 6; i++) {
        p[i] = i + 201;
        p[i + 64] = i + 217;
    }
}

void put_picture_32(s32 where, s32 rows, s32 columns, u16 first_character)
{
    s16 *p;
    s32 value, value2, i;

    if ((first_character >> 11) & 1)
        value = -32;
    else
        value = 32;
    do {
        p = where;
        value2 = first_character;
        i = columns;
        do {
            *p = value2;
            p++;
            value2 = (u16)(value2 + 2);
            i--;
        } while (i > 0);
        where += 128;
        first_character += value;
        rows--;
    } while (rows > 0);
}

void draw_score(void)
{
    s16 *p;
    s16 *q;
    s16 digits[8];
    u32 left;
    s16 i;
    u16 c, d;

    left = score;
    digits[0] = 0;
    for (i = 1; i < 7; i++) {
        digits[i] = (u32)left % 10;
        left = (u32)left / 10;
    }
    p = text_locate(13, 24);
    for (i = 6; i >= 0; i--) {
        c = digits[i];
        if (c > 7)
            c += 16;
        c *= 2;
        c |= 0x5100;
        d = c + 1;
        p[0] = c;
        p[1] = d;
        q = p + 64;
        c += 16;
        d += 16;
        p[64] = c;
        q[1] = d;
        q += 64;
        c += 16;
        d += 16;
        q[0] = c;
        q[1] = d;
        p += 2;
    }
}

void init_panels(void)
{
    fill_text(text_locate(0, 0), 32, 40, 0);
    fill_text(slLocate(0, 0), 64, 40, 0);
    fill_text(slLocate(0, 64), 64, 40, 0);
    put_picture_256(slLocate(1, 84), 7, 9, 0x3402);
    put_picture_256(slLocate(34, 79), 10, 5, 13440);
    fill_text(slLocate(29, 88), 1, 4, 0x3500);
    fill_text(slLocate(29, 89), 2, 10, 0x3500);
    put_picture(text_locate(34, 14), 1, 5, 0x5158);
    put_picture(text_locate(29, 24), 1, 4, 20820);
    draw_panel_frame();
    draw_score();
}

void draw_time(void)
{
    u16 digits[10];
    s32 v = time_left;
    u16 *to;
    u16 base, letter, i;

    if (v < 0)
        v = 0;
    digits[0] = v % 3;
    v /= 3;
    digits[1] = v % 10;
    v /= 10;
    digits[2] = v % 10;
    v /= 10;
    digits[3] = v % 6;
    v /= 6;
    digits[4] = v % 10;
    v /= 10;
    digits[5] = v % 6;
    digits[0] = digits[0] * 3 + (digits[1] & 3);
    to = text_locate(29, 25);
    base = 0x5134;
    if (time_left <= 2699)
        base = (base & 0xFFF) | 0x7000;
    i = 5;
    while (i < 6) {
        letter = base + digits[i--];
        to[0] = letter;
        to[64] = letter + 16;
        to++;
        letter = base + digits[i--];
        to[0] = letter;
        to[64] = letter + 16;
        to++;
        if (i < 6) {
            letter = base + 10;
            to[0] = letter;
            to[64] = letter + 16;
            to++;
        }
    }
}

void draw_speed(void)
{
    s32 v = player.speed_shown;
    s16 digits[2] = {(v % 100) / 10, v / 100};
    s16 *to = text_locate(34, 21);
    s16 length, old;
    u16 letter;

    letter = digits[1] + 0x6165;
    to[0] = letter;
    to[64] = letter + 16;
    to++;
    letter = digits[0] + 0x6165;
    to[0] = letter;
    to[64] = letter + 16;
    length = player.speed_shown * 28 / 1000 * 2;
    old = data_0605C9C8;
    data_0605C9C8 = length;
    if (length != old) {
        if (length - old > 0) {
            length -= old;
            slDMAXCopy(data_060B4700 + old, data_060B6700 + old, length, 7);
        } else {
            old -= length;
            slDMAXCopy(data_060B5000 + length, data_060B6700 + length, old, 7);
        }
        data_06023627 = 1;
    }
}

void draw_energy(void)
{
    s16 *p;
    s16 now, change, rest;

    now = player_energy * 96 / 4096;
    if (now > 95)
        now = 95;
    change = energy_shown - now;
    if (change) {
        if (change < 0) {
            change = change * 7 >> 3;
            if (change)
                change++;
            energy_shown = now + change;
            slDMAXCopy((u8 *)0x60B4740, 0x60B6740, energy_shown * 2, 7);
        } else {
            rest = change * 3 >> 2;
            change >>= 2;
            energy_shown = now + rest;
            for (p = (s16 *)0x60B6740 + energy_shown; change >= 0; change--)
                *(p++) = 0x801F;
        }
        data_06023627 = 1;
    }
    if (!player.unknown_96) {
        change = energy_shown - data_0605EFAC;
        if (change < 0) {
            now = data_0605EFAC * 2;
            *((s16 *)(0x60B6740 + now)) = *((s16 *)(0x60B5040 + now));
            now = --data_0605EFAC * 2;
            *((s16 *)(0x60B6740 + now)) = *((s16 *)(0x60B5040 + now));
            data_06023627 = 1;
        } else
            data_0605EFAC = energy_shown;
    } else
        player.unknown_96--;
}
