/* Kanji */
#include "menu.h"

extern void draw_kanji();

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
