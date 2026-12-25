/* Menu tools */
#include "menu.h"

extern u16 menu_pad_history[]; extern s16 menu_pad_history_at; extern u16 menu_pad_new; extern u8 pads_connected; typedef struct { u8 id, x; u16 data; u8 y[4]; } PadData; extern PadData *pads;
extern void slRotX(), slRotY(), slRotZ();
extern s16 data_060FFCE2, data_060FFD90, data_060FFD92, data_060FFDAC, data_060FFDD0, menu_frames;
extern s32 clear_color_fades(), color_fade_task(), init_parts(), send_palettes(), draw_parts(), part_task(), sound_task(), voice_task_2();
extern void clear_menu_pad(), set_window_1(), set_window_2(), slSynch();

void clear_screens(void)
{
    clear_color_fades();
    color_fade_task();
    send_palettes();
    clear_menu_pad();
    init_parts();
    data_060FFCE2 = 0;
    data_060FFD90 = (data_060FFD92 = 0);
    data_060FFDAC = 0;
    data_060FFDD0 = 0;
    set_window_1(0, 0, 319, 223, 160, 112);
    set_window_2(0, 0, 319, 223, 160, 112);
    menu_frames = 0;
}

void fill_text(s32 which, s32 j, s32 amount, u16 mode)
{
    s16 *p;
    s32 i;

    do {
        p = which;
        i = amount;
        do {
            *p = mode;
            p++;
            i--;
        } while (i > 0);
        which += 128;
        j--;
    } while (j > 0);
}

void put_picture_row(s32 where, s32 rows, s32 columns, u16 first_character)
{
    s16 *p;
    s32 i, value;

    do {
        p = where;
        i = columns;
        do {
            value = first_character;
            first_character++;
            *p = value;
            p++;
            i--;
        } while (i > 0);
        where += 128;
        rows--;
    } while (rows > 0);
}

void put_picture_256(s32 which, s32 j, s32 amount, u16 mode)
{
    s16 *p;
    s32 i;

    do {
        p = which;
        i = amount;
        do {
            *p = mode;
            p++;
            mode += 2;
            i--;
        } while (i > 0);
        which += 128;
        j--;
    } while (j > 0);
}

void clear_menu_pad(void)
{
    s32 i;

    menu_pad_history_at = 0;
    for (i = 0; i <= 6; i++)
        menu_pad_history[i] = 0xFFFF;
    if (pads_connected && pads->id == 2)
        menu_pad_history[i] = pads->data;
    else
        menu_pad_history[i] = 0xFFFF;
    menu_pad_new = 0xFFFF;
}

void print_hex_4(u16 number, s16 *to)
{
    u8 at = 0;
    u8 digit;

    digit = (number >> 12) | 48;
    if (digit > 57)
        digit += 7;
    to[at++] = digit * 2;
    digit = ((number >> 8) | 48) & 63;
    if (digit > 57)
        digit += 7;
    to[at++] = digit * 2;
    digit = ((number >> 4) | 48) & 63;
    if (digit > 57)
        digit += 7;
    to[at++] = digit * 2;
    digit = (number | 48) & 63;
    if (digit > 57)
        digit += 7;
    to[at++] = digit * 2;
}

void print_hex_8(u32 number, s16 *to)
{
    u8 at = 0;
    u8 digit;

    digit = (number >> 28) | 48;
    if (digit > 57)
        digit += 7;
    to[at++] = digit * 2;
    digit = ((number >> 24) | 48) & 63;
    if (digit > 57)
        digit += 7;
    to[at++] = digit * 2;
    digit = ((number >> 20) | 48) & 63;
    if (digit > 57)
        digit += 7;
    to[at++] = digit * 2;
    digit = ((number >> 16) | 48) & 63;
    if (digit > 57)
        digit += 7;
    to[at++] = digit * 2;
    digit = ((number >> 12) | 48) & 63;
    if (digit > 57)
        digit += 7;
    to[at++] = digit * 2;
    digit = ((number >> 8) | 48) & 63;
    if (digit > 57)
        digit += 7;
    to[at++] = digit * 2;
    digit = ((number >> 4) | 48) & 63;
    if (digit > 57)
        digit += 7;
    to[at++] = digit * 2;
    digit = (number | 48) & 63;
    if (digit > 57)
        digit += 7;
    to[at++] = digit * 2;
}

void print_decimal(s16 which, s16 *to)
{
    u8 at = 0;
    s32 powers[4] = {10000, 1000, 100, 10};
    u8 i, digit;

    if (which < 0) {
        to[at++] = 90;
        which = -which;
    } else
        to[at++] = 64;
    for (i = 0; i < 4; i++) {
        digit = which / powers[i];
        to[at++] = (digit + 48) * 2;
        which -= digit * powers[i];
    }
    to[at] = (which + 48) * 2;
}

void print_decimal_fixed(s32 which, s16 *to)
{
    u8 at = 0;
    s32 powers[4] = {10000, 1000, 100, 10};
    s16 v;
    u8 i, digit;

    v = which >> 16;
    if (v < 0) {
        to[at++] = 90;
        v = -v;
    } else
        to[at++] = 64;
    for (i = 0; i < 4; i++) {
        digit = v / powers[i];
        to[at++] = (digit + 48) * 2;
        v -= digit * powers[i];
    }
    to[at] = (v + 48) * 2;
}

void menu_frame(void)
{
    part_task();
    draw_parts();
    color_fade_task();
    send_palettes();
    sound_task();
    voice_task_2();
    slSynch();
    menu_frames++;
}

void rotate_matrix(u8 order, Angles *angle)
{
    switch (order) {
    case 1:
        slRotX((s16)(-angle->x));
        break;
    case 2:
        slRotY((s16)(-angle->y));
        break;
    case 3:
        slRotZ((s16)(-angle->z));
        break;
    case 4:
        slRotX((s16)(-angle->x));
        slRotY((s16)(-angle->y));
        break;
    case 5:
        slRotX((s16)(-angle->x));
        slRotZ((s16)(-angle->z));
        break;
    case 6:
        slRotY((s16)(-angle->y));
        slRotX((s16)(-angle->x));
        break;
    case 7:
        slRotY((s16)(-angle->y));
        slRotZ((s16)(-angle->z));
        break;
    case 9:
        slRotZ((s16)(-angle->z));
        slRotX((s16)(-angle->x));
        break;
    case 8:
        slRotZ((s16)(-angle->z));
        slRotY((s16)(-angle->y));
        break;
    case 10:
        slRotX((s16)(-angle->x));
        slRotY((s16)(-angle->y));
        slRotZ((s16)(-angle->z));
        break;
    case 11:
        slRotX((s16)(-angle->x));
        slRotZ((s16)(-angle->z));
        slRotY((s16)(-angle->y));
        break;
    case 12:
        slRotY((s16)(-angle->y));
        slRotX((s16)(-angle->x));
        slRotZ((s16)(-angle->z));
        break;
    case 13:
        slRotY((s16)(-angle->y));
        slRotZ((s16)(-angle->z));
        slRotX((s16)(-angle->x));
        break;
    case 14:
        slRotZ((s16)(-angle->z));
        slRotX((s16)(-angle->x));
        slRotY((s16)(-angle->y));
        break;
    case 15:
        slRotZ((s16)(-angle->z));
        slRotY((s16)(-angle->y));
        slRotX((s16)(-angle->x));
        break;
    }
}
