/* Save menu */
#include "menu.h"

typedef struct { s8 f0[8]; } Of_save_levels;
extern u16 menu_pad_now, save_pad_before;
extern Of_save_levels save_levels[];
extern s32 data_060FFD34;
extern s16 current_save, save_files[];
extern s32 text_at(), fill_text(), start_color_offset_fade(), menu_frame(), find_saves(), load_game(), save_game(), save_menu_step();
extern s32 set_current_save();
extern void draw_save_score(), put_kanji_row(), slBack1ColSet(), draw_save_frame(), slSynch(), init_save_menu(), slTVOn();

void put_picture(which, j, amount, mode)
    s32 which;
    s32 j;
    s32 amount;
    u16 mode;
{
    s16 *p;
    s32 value, i, value2;

    do {
        p = which;
        value = mode;
        i = amount;
        do {
            value2 = value;
            value = (u16)(value + 1);
            *p = value2;
            p++;
            i--;
        } while (i > 0);
        which += 128;
        mode += 16;
        j--;
    } while (j > 0);
}

void draw_save_navigators(s32 number)
{
    s16 *text2;
    Of_save_levels *save_level;
    s16 values[8];
    s32 text, i;

    values[0] = 16720;
    values[1] = 0x4153;
    values[2] = 0x4156;
    values[3] = 0x4159;
    values[4] = 0x415C;
    values[5] = 0x4180;
    values[6] = 0x4183;
    values[7] = 0x4186;
    text2 = text_at(0x25E30000, 17, (u8)(number * 6 + 5));
    text = text_at(0x25E30000, 17, (u8)(number * 6 + 6));
    for (i = 0; i <= 6; i++) {
        save_level = &save_levels[number];
        if (save_level->f0[i] >= 0) {
            *text2 = 393;
            text2++;
            *text2 = 394;
            text2++;
            *text2 = save_level->f0[i] + 0x118B;
            text2++;
            put_picture(text, 3, 3, (u16)values[i]);
            text += 6;
        }
    }
}

void draw_save(number)
    s32 number;
{
    u8 value;

    if ((u16)number <= 3) {
        value = number * 6 + 5;
        fill_text(text_at(0x25E30000, 6, value), 2, 32, 0);
        fill_text(text_at(0x25E30000, 2, (u8)(number * 6 + 7)), 2, 36, 0);
        put_picture(text_at(0x25E30000, 6, value), 2, 9, 512);
        put_picture(text_at(0x25E30000, 15, value), 2, 1, (u16)(number + 521));
        draw_save_score(number);
        draw_save_navigators(number);
    }
}

void draw_empty_save(number, value)
    s32 number;
    s32 value;
{
    s32 text, text2;

    if ((u16)number <= 3) {
        fill_text(text_at(0x25E30000, 6, (u8)(number * 6 + 5)), 2, 32, 0);
        fill_text(text_at(0x25E30000, 2, (u8)(number * 6 + 7)), 2, 36, 0);
        switch (value) {
        case 0:
            put_kanji_row(text = text_at(0x25E30000, 10, (u8)(number * 6 + 6)), 21120, 9);
            break;
        case 1:
            put_kanji_row(text_at(0x25E30000, 8, (u8)(number * 6 + 5)), 0x52C0, 12);
            put_kanji_row(text_at(0x25E30000, 6, (u8)(number * 6 + 7)), 0x52F0, 15);
            break;
        case 2:
            put_kanji_row(text2 = text_at(0x25E30000, 8, (u8)(number * 6 + 6)), 0x5340, 14);
            break;
        }
    }
}

void hide_save_message(void)
{
    Vector value = {-256, -256, -256};
    Vector value2 = {0, 0, 0};
    Vector value3 = {-192, -192, -192};

    start_color_offset_fade(0, 66, 256, &value2, &value2);
    slBack1ColSet(0x25E7FFFE, 0x8000);
    data_060FFD34 = 0;
}

void draw_save_menu(void)
{
    s32 i, value, value2;

    put_picture(text_at(0x25E30000, 8, 2), 2, 16, 544);
    put_picture(text_at(0x25E30000, 24, 2), 2, 10, 576);
    for (i = 0; i <= 3; i++) {
        value = 0;
        if (current_save == i)
            value = 1;
        draw_save_frame(i, value);
        if (!save_files[i * 4])
            draw_save(i, value);
        else {
            value2 = 1;
            if (save_files[i * 4] > 0)
                value2 = 0;
            if (save_files[i * 4] == -1)
                value2 = 1;
            if (save_files[i * 4] < -1)
                value2 = 2;
            draw_empty_save(i, value2);
        }
    }
}

s32 save_pad_pressed(void)
{
    u16 v, now;

    now = menu_pad_now;
    v = now | ~save_pad_before;
    save_pad_before = now;
    now = 0;
    if ((v & 0xF00) != 0xF00)
        now = 1;
    return now;
}

void end_save_menu(void)
{
    s32 i;

    i = 0;
    do {
        i++;
        menu_frame();
    } while (i <= 23);
    slSynch();
}

void save_menu(void)
{
    Vector value = {-256, -256, -256};
    Vector value2 = {0, 0, 0};
    Vector value3 = {-80, -80, -80};

    set_current_save(-1);
    save_game();
    find_saves();
    init_save_menu();
    start_color_offset_fade(0, 67, 32, &value, &value2);
    slSynch();
    slTVOn();
    slSynch();
    do {
        menu_frame();
    } while (!save_menu_step());
    slBack1ColSet(0x25E7FFFE, 0x8000);
    start_color_offset_fade(0, 67, 16, &value2, &value);
    load_game();
    set_current_save(current_save);
    save_game();
    end_save_menu();
}
