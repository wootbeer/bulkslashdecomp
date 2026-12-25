/* Options */
#include "menu.h"

typedef struct { s8 * f0; s32 f4; s32 f8; } Of_data_0602FD80;
extern u8 VDP2_VRAM[], navigators_cleared[], data_060271AC[], data_060271B4[], data_060271BC[], data_0602745C[], data_06027464[];
extern s32 data_060FFD30, data_060FFD34, data_060FFD40, data_060FFD44, data_060366F0, stereo_choice;
extern s16 voice_choice, voice_choice_count, voice_navigator, voice_navigators[], difficulty, strength, data_06036722;
extern u16 voice_number, data_060366F6, pad_type, stereo;
extern Of_data_0602FD80 data_0602FD80[];
extern s32 clear_menu_pad(), slDynamicFrame(), slScrAutoDisp(), fill_text();
extern void slCharNbg0(), slCharNbg1(), slMapNbg0(), slMapNbg1(), slPageNbg0(), slPageNbg1(), slPlaneNbg0(), slPlaneNbg1(), slPriority();
extern void slScrPosNbg1(), slScrTransparent(), slSetScrTVMode(), slVRAMMode(), slScrWindow0(), slScrWindowMode();

void init_options(void)
{
    s32 i, j;

    slSetScrTVMode(24);
    slDynamicFrame(1);
    slVRAMMode(0);
    slVRAMMode(1);
    slCharNbg0(16, 0);
    slPageNbg0(VDP2_VRAM, 0, 0xC000);
    slMapNbg0(0x25E18000, 0x25E18000, 0x25E18000, 0x25E18000);
    slPlaneNbg0(1);
    slCharNbg1(0, 0);
    slPageNbg1(0x25E20000, 2048, 0xC000);
    slMapNbg1(0x25E30000, 0x25E30000, 0x25E30000, 0x25E30000);
    slPlaneNbg1(0);
    slScrTransparent(0);
    slPriority(1, 1);
    slPriority(0, 2);
    slPriority(-7, 3);
    data_060FFD30 = (data_060FFD34 = (data_060FFD40 = (data_060FFD44 = 0)));
    slScrAutoDisp(3);
    slScrPosNbg1(-0x400000, 0);
    clear_menu_pad();
    i = 0;
    for (j = 0; j <= 6; j++) {
        if (navigators_cleared[j]) {
            voice_navigators[i] = j;
            i++;
        }
    }
    if (!i) {
        voice_navigators[0] = 0;
        i = 1;
        voice_choice_count = 20;
    } else
        voice_choice_count = i * 76;
    for (; i <= 7; i++)
        voice_navigators[i] = -1;
    voice_navigator = (voice_number = (voice_choice = 0));
}

s32 text_at(s32 screen, s32 column, s32 row)
{
    return screen + ((column & 63) + (row & 63) * 64) * 2;
}

void draw_menu_digit(s32 digit, s16 *where, u16 color)
{
    s32 value;

    value = (((digit + 1 >> 3) * 48 + ((digit + 1) & 7) * 2) | color) + data_060366F6;
    *where = value;
    where[1] = value + 1;
    where[64] = value + 16;
    where[65] = value + 17;
    where[128] = value + 32;
    where[129] = value + 33;
}

void draw_menu_letter(s32 letter, s16 *where, u16 color)
{
    s32 value;

    value = (((letter - 65 >> 3) * 48 + ((letter - 65) & 7) * 2 + 96) | color) + data_060366F6;
    *where = value;
    where[1] = value + 1;
    where[64] = value + 16;
    where[65] = value + 17;
    where[128] = value + 32;
    where[129] = value + 33;
}

void draw_menu_text(s8 *text, s16 *where, u16 color)
{
    s8 c;

    while (c = *(text++)) {
        if (c != ' ')
            draw_menu_letter(c, where, color);
        else {
            where[0] = *((s16 *)(&data_060366F6));
            where[1] = *((s16 *)(&data_060366F6));
            where[64] = *((s16 *)(&data_060366F6));
            where[65] = *((s16 *)(&data_060366F6));
            where[128] = *((s16 *)(&data_060366F6));
            where[129] = *((s16 *)(&data_060366F6));
        }
        where += 2;
    }
}

void draw_options(void)
{
    s32 i;

    slScrWindow0(0, 0, 640, 448);
    slScrWindowMode(0, 3);
    fill_text(text_at(0x25E30000, 0, 0), 64, 64, 0x1000);
    for (i = 0; *data_0602FD80[i].f0 != 32; i++)
        draw_menu_text(data_0602FD80[i].f0, text_at(0x25E30000, (u8)(data_0602FD80[i].f4 * 2), (u8)(data_0602FD80[i].f8 * 4)), 0x1000);
    draw_menu_text(data_0602FD80[8].f0, text_at(0x25E30000, (u8)(data_0602FD80[8].f4 * 2), (u8)(data_0602FD80[8].f8 * 4)), 0);
}

void draw_difficulty(s32 index)
{
    struct 
{ s32 f0; s32 f4; s32 f8; } value[3] = { { data_060271AC, 20, 3}, { data_060271B4, 20, 3}, { data_060271BC, 20, 3}};

    draw_menu_text(value[index].f0, text_at(0x25E30000, (u8)(value[index].f4 * 2), (u8)(value[index].f8 * 4)), 0);
}

void draw_music_number(s32 which)
{
    draw_menu_digit(which / 10, text_at(0x25E30000, 40, 24), 0);
    draw_menu_digit(which % 10, text_at(0x25E30000, 42, 24), 0);
}

void draw_sound_number(s32 which)
{
    draw_menu_digit(which / 10, text_at(0x25E30000, 40, 28), 0);
    draw_menu_digit(which % 10, text_at(0x25E30000, 42, 28), 0);
}

void draw_voice_number(s32 which)
{
    draw_menu_digit(which / 100, text_at(0x25E30000, 40, 32), 0);
    draw_menu_digit(which / 10 - which / 100 * 10, text_at(0x25E30000, 42, 32), 0);
    draw_menu_digit(which % 10, text_at(0x25E30000, 44, 32), 0);
}

void draw_unused_number(s32 number)
{
    draw_menu_digit(number / 10, text_at(0x25E30000, 48, 32), 0);
    draw_menu_digit(number % 10, text_at(0x25E30000, 50, 32), 0);
}

void draw_stereo(s32 index)
{
    struct 
{ s32 f0; s32 f4; s32 f8; } value[2] = { { data_0602745C, 20, 4}, { data_06027464, 20, 4}};

    draw_menu_text(value[index].f0, text_at(0x25E30000, (u8)(value[index].f4 * 2), (u8)(value[index].f8 * 4)), 0);
}

s32 step_number(s16 number, s16 step, s16 highest)
{
    s16 result;

    result = number + step;
    if (step >= 0) {
        if (result > highest)
            result = 0;
    } else if (result < 0)
        result = highest;
    return result;
}

void read_options(void)
{
    strength = difficulty;
    stereo_choice = stereo;
    data_060366F0 = pad_type;
}

void write_options(void)
{
    difficulty = strength;
    stereo = data_06036722;
}
