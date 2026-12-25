/* Save menu */
#include "menu.h"

typedef struct { s8 f0[8]; } Of_save_levels;
/* 13 of 276 words differ of 350 bytes,  */
extern s16 menu_choice, current_save, VDP2_SCXN2, VDP2_SCYN2, VDP2_SCXN3, VDP2_SCYN3, save_message_shown, menu_frames;
extern u8 save_text_which[], save_text_none[], save_text_full[], save_text_broken[], save_text_loaded[], save_text_saved[];
extern s32 VDP2_SCXIN0, VDP2_SCYIN0, VDP2_SCXIN1, VDP2_SCYIN1, save_scores[];
extern s8 save_levels[][8];
extern SaveFile save_files[];
extern u16 menu_pad_now, save_pad_before, menu_pad_new;
extern s32 clear_screens(), color_fade_task(), draw_kanji_text(), fill_text(), send_palettes(), slDynamicFrame(), slScrAutoDisp(), text_at();
extern s32 start_color_offset_fade(), sound_play(), save_game(), reset_save(), read_menu_pad(), load_game(), menu_frame(), find_saves();
extern s32 set_current_save();
extern void draw_save_menu(), read_all_saves(), slBack1ColSet(), slCharNbg0(), slCharNbg1(), slMapNbg0(), slMapNbg1(), slPageNbg0(), slPageNbg1();
extern void slPlaneNbg0(), slPlaneNbg1(), slPriority(), slScrTransparent(), slSetScrTVMode(), slSpriteColMode(), slSpriteType(), slSynch();
extern void slTVOff(), slTVOn();

void init_save_menu(void)
{
    s8 *to;
    Vector unused;
    s16 i;

    slTVOff();
    slSynch();
    clear_screens();
    slSetScrTVMode(0);
    slDynamicFrame(1);
    slCharNbg0(0, 0);
    slPageNbg0(0x25E38000, 2048, 0x8000);
    slMapNbg0(0x25E34000, 0x25E34000, 0x25E34000, 0x25E34000);
    slPlaneNbg0(0);
    slCharNbg1(0, 0);
    slPageNbg1(0x25E20000, 2048, 0x8000);
    slMapNbg1(0x25E30000, 0x25E30000, 0x25E30000, 0x25E30000);
    slPlaneNbg1(0);
    slScrTransparent(0);
    slPriority(1, 4);
    slPriority(0, 2);
    slPriority(-7, 3);
    slSpriteType(2);
    slSpriteColMode(1);
    fill_text(0x25E34000, 64, 64, 0);
    fill_text(0x25E30000, 64, 64, 0);
    slBack1ColSet(0x25E7FFFE, 0x8000);
    color_fade_task();
    send_palettes();
    VDP2_SCXIN0 = (VDP2_SCYIN0 = (VDP2_SCXIN1 = (VDP2_SCYIN1 = 0)));
    VDP2_SCXN2 = (VDP2_SCYN2 = (VDP2_SCXN3 = (VDP2_SCYN3 = 0)));
    slScrAutoDisp(67);
    menu_choice = ((&menu_choice)[1] = current_save);
    save_message_shown = 0;
    to = 0x25E38000;
    for (i = 0; i <= 127; i++) {
        *to = 0;
        to++;
    }
    draw_kanji_text(save_text_none, 0x25E25000);
    draw_kanji_text(save_text_full, 0x25E25800);
    draw_kanji_text(save_text_broken, 0x25E26800);
    draw_kanji_text(save_text_which, 635666560);
    read_all_saves();
    draw_save_menu();
}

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

void put_kanji_row(s16 *where, u16 character, s16 count)
{
    while (--count >= 0) {
        *where = character++;
        where[1] = character++;
        where[64] = character++;
        where[65] = character++;
        where += 2;
    }
}

void draw_save_score(s32 number)
{
    s32 powers[6] = {1000000, 100000, 10000, 1000, 100, 10};
    s32 to, score, digit, started, i, zero;

    to = text_at(0x25E30000, 3, (u8)(number * 6 + 7));
    put_picture(to, 2, 5, 409);
    score = save_scores[number];
    to += 10;
    zero = 0x11C0;
    started = 0;
    for (i = 0; i <= 5; i++) {
        digit = (u32)score / powers[i];
        if (digit && !started)
            started = 1;
        if (started)
            put_picture(to, 2, 1, (u16)(zero + digit));
        score -= digit * powers[i];
        to += 2;
    }
    put_picture(to, 2, 1, (u16)(score + zero));
    to += 2;
    put_picture(to, 2, 1, zero);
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
        save_level = &((Of_save_levels *)save_levels)[number];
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

void draw_save_frame(number, chosen)
    s32 number;
    s32 chosen;
{
    s32 color;
    s16 x, y;

    if ((u16)number <= 3) {
        if (chosen)
            color = 0x5000;
        else
            color = 0x6000;
        x = 1;
        y = number * 6 + 4;
        put_picture(text_at(0x25E30000, (u8)x, (u8)y), 2, 4, (u16)((color | 480) + number * 4));
        fill_text(text_at(0x25E30000, (u8)(x + 4), (u8)y), 1, 33, color | 436);
        fill_text(text_at(0x25E30000, (u8)(x + 1), (u8)(y + 5)), 1, 36, color | 436);
        fill_text(text_at(0x25E30000, (u8)x, (u8)(y + 2)), 3, 1, color | 437);
        fill_text(text_at(0x25E30000, (u8)(x + 37), (u8)(y + 1)), 4, 1, color | 437);
        *((s16 *)text_at(0x25E30000, (u8)x, (u8)(y + 5))) = color | 434;
        *((s16 *)text_at(0x25E30000, (u8)(x + 37), (u8)y)) = color | 433;
        *((s16 *)text_at(0x25E30000, (u8)(x + 37), (u8)(y + 5))) = color | 435;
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

void show_save_message(s32 which)
{
    Vector black = {-256, -256, -256};
    Vector normal = {0, 0, 0};
    Vector dark = {-192, -192, -192};

    fill_text(0x25E34000, 64, 64, 0);
    switch (which) {
    case 0:
        draw_kanji_text(save_text_which, 635666560);
        put_kanji_row(text_at(0x25E34000, 4, 38), 0x5000, 16);
        put_kanji_row(text_at(0x25E34000, 4, 41), 0x5040, 16);
        put_kanji_row(text_at(0x25E34000, 4, 44), 0x5080, 16);
        put_kanji_row(text_at(0x25E34000, 4, 47), 0x50C0, 16);
        put_kanji_row(text_at(0x25E34000, 4, 50), 0x5100, 16);
        put_kanji_row(text_at(0x25E34000, 4, 53), 20800, 16);
        put_kanji_row(text_at(0x25E34000, 4, 56), 0x5180, 9);
        break;
    case 1:
        draw_kanji_text(save_text_loaded, 635666560);
        put_kanji_row(text_at(0x25E34000, 4, 48), 0x5000, 16);
        put_kanji_row(text_at(0x25E34000, 4, 51), 0x5040, 7);
        break;
    case 2:
        draw_kanji_text(save_text_saved, 635666560);
        put_kanji_row(text_at(0x25E34000, 4, 48), 0x5000, 16);
        put_kanji_row(text_at(0x25E34000, 4, 51), 0x5040, 7);
        break;
    }
    start_color_offset_fade(0, 66, 16, &normal, &dark);
    slBack1ColSet(0x25E7FFFE, 0x8000);
    VDP2_SCYIN0 = 0x1000000;
}

void hide_save_message(void)
{
    Vector value = {-256, -256, -256};
    Vector value2 = {0, 0, 0};
    Vector value3 = {-192, -192, -192};

    start_color_offset_fade(0, 66, 256, &value2, &value2);
    slBack1ColSet(0x25E7FFFE, 0x8000);
    VDP2_SCYIN0 = 0;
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
        if (!((s16 *)save_files)[i * 4])
            draw_save(i, value);
        else {
            value2 = 1;
            if (((s16 *)save_files)[i * 4] > 0)
                value2 = 0;
            if (((s16 *)save_files)[i * 4] == -1)
                value2 = 1;
            if (((s16 *)save_files)[i * 4] < -1)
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

s32 save_menu_step(void)
{
    Vector black = {-256, -256, -256};
    Vector normal = {0, 0, 0};
    Vector dark = {-192, -192, -192};
    s32 i, chosen, error;
    u16 moved, pad, pressed;

    if (menu_frames & 3)
        return 0;
    moved = 0;
    pad = read_menu_pad();
    if (!((pad >> 12) & 1)) {
        moved = 1;
        menu_choice--;
    }
    if (!((pad >> 13) & 1)) {
        menu_choice++;
        moved++;
    }
    menu_choice &= 3;
    if (moved) {
        sound_play(0);
        for (i = 0; i <= 3; i++) {
            if (i == menu_choice)
                chosen = 1;
            else
                chosen = 0;
            draw_save_frame(i, chosen);
        }
        if (save_message_shown) {
            hide_save_message();
            save_message_shown = 0;
        }
    }
    pad = *((s16 *)(&menu_pad_now));
    pressed = menu_pad_new;
    *((s16 *)(&save_pad_before)) = pad;
    if (save_message_shown) {
        if ((pressed & 0xF00) != 0xF00) {
            hide_save_message();
            save_message_shown = 0;
        }
    } else {
        if (!((pressed >> 8) & 1)) {
            sound_play(22);
            return 1;
        }
        if ((pressed & 0xE00) != 0xE00) {
            error = 0;
            if (!save_files[menu_choice].status) {
                *((u16 *)(&current_save)) = menu_choice;
                if (load_game()) {
                    show_save_message(1);
                    save_message_shown = 1;
                    error = 1;
                }
            } else if (save_files[menu_choice].status > 0) {
                *((u16 *)(&current_save)) = menu_choice;
                reset_save();
                if (save_game()) {
                    show_save_message(2);
                    save_message_shown = 1;
                    error++;
                }
            } else {
                show_save_message(0);
                save_message_shown = 1;
                error++;
            }
            if (!error) {
                sound_play(1);
                return 1;
            }
            sound_play(24);
            *((u16 *)(&current_save)) = (&menu_choice)[1];
        }
    }
    return 0;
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
