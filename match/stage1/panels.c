/* Panels */
#include "stage.h"

extern s32 slTransferEntry(), fill_text(), put_picture(), put_picture_256(), slLocate();
extern void draw_panel_frame(), draw_score();

s32 text_locate(s32 which, s32 value)
{
    return &text_screen[(which & 63) + (value & 31) * 64];
}

void send_text_screen(void)
{
    slTransferEntry(text_screen, 635944960, 0x1000);
}

void put_picture_32(s32 which, s32 j, s32 amount, u16 mode)
{
    s16 *p;
    s32 value, value2, i;

    if ((mode >> 11) & 1)
        value = -32;
    else
        value = 32;
    do {
        p = which;
        value2 = mode;
        i = amount;
        do {
            *p = value2;
            p++;
            value2 = (u16)(value2 + 2);
            i--;
        } while (i > 0);
        which += 128;
        mode += value;
        j--;
    } while (j > 0);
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
