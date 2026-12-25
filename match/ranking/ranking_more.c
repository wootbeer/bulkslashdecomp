/* Ranking more */
#include "menu.h"

typedef struct { s32 score; u8 stage, navigator, name[4]; } RankingU;
extern RankingU rankings[];
extern void draw_ranking_digit(), draw_ranking_letter(), draw_ranking_text();

void draw_ranking_line(s8 place, u16 *to, u16 color)
{
    s32 parts[7] = {10000000, 1000000, 100000, 10000, 1000, 100, 10};
    s16 faces[8] = {0x150, 0x153, 0x156, 0x159, 0x15C, 0x180, 0x183, 0x186};
    s32 i, digit, shown;
    u32 score;

    if (place > 8) {
        draw_ranking_digit((place + 1) / 10, to, (u16)(color + 0x1000));
        to += 2;
        draw_ranking_digit((place + 1) % 10, to, (u16)(color + 0x1000));
        to += 6;
    } else {
        to += 2;
        draw_ranking_digit(place + 1, to, (u16)(color + 0x1000));
        to += 6;
    }
    score = rankings[place].score;
    shown = 0;
    for (i = 0; i <= 6; i++) {
        digit = score / parts[i];
        if (digit && !shown)
            shown = 1;
        if (shown)
            draw_ranking_digit(digit, to, color);
        score -= digit * parts[i];
        to += 2;
    }
    draw_ranking_digit(score, to, color);
    to += 2;
    draw_ranking_digit(0, to, color);
    to += 5;
    if (rankings[place].stage <= 6) {
        to += 2;
        draw_ranking_digit(rankings[place].stage + 1, to, (u16)(color + 0x1000));
        to += 10;
    } else {
        draw_ranking_text("ALL", to, color);
        to += 12;
    }
    digit = (u16)(faces[rankings[place].navigator] | 0x4A00);
    to[0] = digit;
    to[1] = digit + 1;
    to[2] = digit + 2;
    to[64] = digit + 16;
    to[65] = digit + 17;
    to[66] = digit + 18;
    to[128] = digit + 32;
    to[129] = digit + 33;
    to[130] = digit + 34;
    to += 8;
    for (i = 0; i <= 2; i++) {
        if (!rankings[place].name[i])
            break;
        draw_ranking_letter(rankings[place].name[i], to, color);
        to += 2;
    }
}
