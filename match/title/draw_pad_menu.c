#include "menu.h"

extern s16 menu_choice, pad_line_first[], pad_line_length[];
extern void draw_text_cells();

void draw_pad_menu(void)
{
    s16 places[20][2] = {
        { 4, 2 }, { 4, 5 }, { 4, 8 }, { 4, 11 }, { 13, 1 },
        { 21, 1 }, { 28, 2 }, { 30, 5 }, { 30, 8 }, { 30, 11 },
        { 4, 16 }, { 4, 19 }, { 4, 22 }, { 4, 25 }, { 13, 15 },
        { 21, 15 }, { 28, 16 }, { 30, 19 }, { 30, 22 }, { 30, 25 }
    };
    s16 orders[3][20] = {
        { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 2, 3, 4, 5, 6, 12, 8, 9 },
        { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 4, 5, 2, 3, 6, 12, 8, 9 },
        { 0, 1, 4, 5, 2, 3, 6, 7, 8, 9, 10, 11, 4, 5, 2, 3, 6, 12, 8, 9 }
    };
    s16 i, text;

    for (i = 0; i <= 19; i++) {
        text = orders[menu_choice][i];
        draw_text_cells((u16)pad_line_first[text], places[i][0] + (s16 *)0x25E38000 + places[i][1] * 64, pad_line_length[text]);
    }
}
