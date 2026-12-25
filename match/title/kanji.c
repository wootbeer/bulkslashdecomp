/* Kanji */
#include "menu.h"

extern u8 WORK_RAM_LOW[];

void kanji_place(s32 *to, s32 *to2)
{
    if (*to <= 159)
        if (*to2 <= 158)
            *to = *to * 2 - 225;
        else
            *to = *to * 2 - 224;
    else if (*to2 <= 158)
        *to = *to * 2 - 353;
    else
        *to = *to * 2 - 352;
    if (*to2 <= 126)
        *to2 -= 31;
    else if (*to2 <= 158)
        *to2 -= 32;
    else
        *to2 -= 126;
}

void draw_kanji(u8 *character, s8 *to)
{
    u16 *line;
    s8 *p;
    s32 x, y, mask, row, column, pixel;
    u32 code;
    u8 high, low;

    high = *(character++);
    low = *character;
    code = (high << 8) | low;
    row = code >> 8;
    column = code - (row << 8);
    kanji_place(&row, &column);
    line = (u16 *)(((row - 33) * 94 + (column - 33)) * 32 + 0x200000);
    for (y = 0; y <= 15; y++) {
        mask = 0x8000;
        for (x = 0; x <= 15; x++) {
            p = to + (x % 8 >> 1) + (x & 0xFFF8) * 4 + y % 8 * 4 + (y & 0xFFF8) * 8;
            if (*line & mask)
                if (!((x % 8) & 1))
                    pixel = 16;
                else
                    *p = pixel | 1;
            else if (!((x % 8) & 1))
                pixel = 0;
            else
                *p = pixel;
            mask >>= 1;
        }
        line++;
    }
}

void draw_kanji_256(u8 *character, s8 *to)
{
    u16 *line;
    s8 *p;
    s32 x, y, mask, row, column;

    row = *character;
    column = *((u16 *)character) - (row << 8);
    kanji_place(&row, &column);
    line = ((row - 33) * 94 + (column - 33)) * 32 + 0x200000;
    for (y = 0; y <= 15; y++) {
        mask = 0x8000;
        for (x = 0; x <= 15; x++) {
            p = to + x % 8 + (x & 0xFFF8) * 8 + y % 8 * 8 + (y & 0xFFF8) * 16;
            if (*line & mask)
                *p = 1;
            else
                *p = 0;
            mask >>= 1;
        }
        line++;
    }
}

void put_kanji_16(u16 number, s16 *where)
{
    u16 value;

    value = (number * 4) | 2048;
    *where = value;
    where[1] = value + 1;
    where[64] = value + 2;
    where[65] = value + 3;
}

void put_kanji_256(u16 first_character, s16 *where)
{
    *where = first_character;
    where[1] = first_character + 2;
    where[64] = first_character + 4;
    where[65] = first_character + 6;
}

s32 draw_kanji_text(u8 *to, s32 value)
{
    s32 result;

    result = 0;
    while (*to) {
        draw_kanji(to, value);
        value += 128;
        to += 2;
        result++;
    }
    return result;
}
