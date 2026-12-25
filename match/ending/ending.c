/* Ending */
#include "menu.h"

typedef struct { s16 character, line, lines, stop, unknown_8, unknown_A, wait; } StaffRoll;
typedef struct { s16 unknown_0, unknown_2, choice; } Menu;
extern u8 data_060B0000[], VDP2_CRAM[], VDP2_VRAM[], data_06028EC4[], staff_roll_lengths[], staff_roll_columns[], WORK_RAM_LOW[], data_060279B8[];
extern u8 navigators_cleared[];
extern s8 data_060FFC12, data_06014F83;
extern s32 data_060FFC3C, data_060FFD30, data_060FFD34, data_060FFC68;
extern s16 ending_result, next_program, staff_roll_wait[], data_06014F88[], data_06014F82, navigator, navigator_level, data_060AEA96, menu_frames;
extern s16 stage, data_06014F84, data_06014F86, data_06014F8C, data_06014F80[];
extern StaffRoll data_06014F7C;
extern Part parts[64];
extern u16 stages_cleared;
extern s32 ending_loop(), clear_screens(), draw_staff_kanji(), fill_text(), slScrAutoDisp(), cd_music_fade_out(), cd_music_stop();
extern s32 cd_music_task(), draw_movie(), menu_frame(), cd_music_play(), play_ending_movie(), soft_reset_asked(), start_color_offset_fade();
extern s32 slMulFX(), slCos(), slSin();
extern void free(), slBack1ColSet(), slCharNbg0(), slMapNbg0(), slPageNbg0(), slPlaneNbg0(), slPriority(), slScrTransparent(), slSynch();
extern void slTVOff(), draw_kanji(), staff_roll_line(), slTVOn(), memcpy();

void run_ending(void)
{
    data_060FFC3C = data_060B0000;
    data_060FFC12 = 1;
    ending_loop();
    if (ending_result < 0) {
        next_program = -1;
        return;
    }
    next_program = 0;
}

void init_staff_roll(void)
{
    u16 *to;
    s16 i;

    slTVOff();
    slSynch();
    clear_screens();
    slCharNbg0(0, 0);
    slPageNbg0(VDP2_VRAM, 0, 0xC000);
    slPlaneNbg0(0);
    slMapNbg0(0x25E1E000, 0x25E1E000, 0x25E1E000, 0x25E1E000);
    slScrTransparent(0);
    slPriority(1, 2);
    slPriority(-7, 1);
    to = VDP2_CRAM;
    for (i = 0; i <= 15; i++) {
        *to = 0xFFFF;
        to++;
    }
    to = 0x25E1DFE0;
    for (i = 0; i <= 15; i++) {
        *to = 0;
        to++;
    }
    fill_text(0x25E1E000, 64, 64, 3839);
    data_060FFD30 = (data_060FFD34 = 0);
    slBack1ColSet(0x25E7FFFE, 0x8000);
    slScrAutoDisp(65);
    data_06014F7C.character = 0;
    data_06014F7C.line = 0;
    data_06014F7C.lines = draw_staff_kanji(data_06028EC4, VDP2_VRAM);
    data_06014F7C.stop = -1;
    staff_roll_wait[0] = -1;
    data_06014F7C.wait = 256;
    ending_result = 0;
}

s32 draw_staff_kanji(text, to)
    u8 *text;
    s32 to;
{
    s16 character, line, column, length;

    character = 0;
    line = 0;
    while (*text) {
        if (*text == 1) {
            column = 1;
            text++;
        } else
            column = 0;
        length = 0;
        while (*text) {
            if (!(*text == 0x81 && text[1] == 0x40)) {
                draw_kanji(text, to);
                to += 128;
                staff_roll_columns[character++] = column;
                length++;
            }
            column += 2;
            text += 2;
        }
        staff_roll_lengths[line++] = length;
        text++;
    }
    return line;
}

void staff_roll_step(void)
{
    Vector unused;

    if (data_06014F7C.wait)
        data_06014F7C.wait--;
    else {
        if (data_06014F7C.line < data_06014F7C.lines && !((data_060FFD34 >> 16) % 24)) {
            staff_roll_line();
            if (data_06014F7C.line == data_06014F7C.lines)
                data_06014F7C.stop = 32;
        }
        if (data_06014F7C.stop) {
            data_060FFD34 += 0x10000;
            if (data_06014F7C.stop > 0 && !(--data_06014F7C.stop))
                staff_roll_wait[0] = 256;
        }
    }
}

void end_staff_roll(void)
{
    s32 value;

    cd_music_fade_out(32);
    value = 0;
    do {
        value++;
        cd_music_task();
        draw_movie();
        menu_frame();
    } while (value <= 31);
    cd_music_stop();
}

s32 ending_loop(void)
{
    Vector value = {-256, -256, -256};
    Vector value2 = {0, 0, 0};
    Vector value3 = {-80, -80, -80};

    init_staff_roll();
    slSynch();
    slTVOn();
    slSynch();
    if (!play_ending_movie(1, 0)) {
        start_color_offset_fade(0, 64, 16, &value2, &value3);
        cd_music_play(1);
        while (!ending_result) {
            cd_music_task();
            draw_movie();
            menu_frame();
            if (staff_roll_wait[0] > 0 && !(--staff_roll_wait[0]))
                ending_result = 1;
            staff_roll_step();
            if (soft_reset_asked())
                ending_result = -1;
        }
        start_color_offset_fade(0, 64, 16, &value3, &value);
        start_color_offset_fade(1, 3, 16, &value2, &value);
        end_staff_roll();
        slScrAutoDisp(0);
        if (ending_result >= 0 && navigator >= 0 && navigator_level > 0x1FFF) {
            menu_frame();
            menu_frame();
            play_ending_movie(navigator + 2, 1);
        }
    }
}

void part_stage_head(s16 part2)
{
    s8 part;
    s32 z2;

    part = parts[part2].after;
    if (parts[part2].flags > 0) {
        parts[part2].flags |= -32640;
        parts[part2].draw_flags |= 768;
        parts[part2].position.x = 0;
        z2 = (data_060FFC68 >> 1) | 1;
        parts[part2].position.z = z2;
        parts[part2].model = 0;
        parts[part2].color = 0x4080;
        parts[part].position.x = 0;
        parts[part].position.z = z2;
        parts[part].flags |= 128;
        parts[part].draw_flags |= -0x7C80;
        if (!stages_cleared)
            parts[part].model = 8;
        else
            parts[part].model = 26;
        parts[part].color = 0x4080;
        parts[part2].work[0] = 32;
    }
    if (!parts[part2].step) {
        parts[part2].position.y = slMulFX(parts[part2].work[0] * 512 << 2, -0x400000) - 0x500000;
        parts[part].position.y = slMulFX(parts[part2].work[0] * 512 << 2, WORK_RAM_LOW) + 0x600000;
        if (!(--parts[part2].work[0]))
            parts[part2].step++;
    }
}

void part_briefing_title(s16 part2)
{
    s8 part;

    part = parts[part2].after;
    if (parts[part2].flags > 0) {
        parts[part2].flags |= -32640;
        parts[part2].draw_flags |= 768;
        parts[part2].position.x = -0x200000;
        parts[part2].position.z = (data_060FFC68 >> 1) | 1;
        parts[part2].model = 16;
        parts[part2].color = 0x4080;
        parts[part].flags |= 128;
        parts[part].draw_flags |= 768;
        parts[part].position.x = 0x800000;
        parts[part].position.z = 0;
        parts[part].position.y = 0;
        parts[part].model = 43;
        parts[part].color = 0x4080;
        parts[part2].work[0] = 32;
    }
    if (!parts[part2].step) {
        parts[part2].position.y = slMulFX(parts[part2].work[0] * 512 << 2, WORK_RAM_LOW) + 0x600000;
        if (!(--parts[part2].work[0]))
            parts[part2].step++;
    }
}

void part_briefing_arrow(s16 part)
{
    if (parts[part].flags > 0) {
        parts[part].flags |= -32640;
        parts[part].draw_flags |= 768;
        parts[part].position.x = -0x380000;
        parts[part].position.y = -0x180000;
        parts[part].position.z = (data_060FFC68 >> 1) | 1;
        parts[part].hidden = -1;
        parts[part].model = 27;
        parts[part].color = 0x40C0;
    }
    if (!parts[part].step) {
        if (!(menu_frames & 7)) {
            parts[part].frame++;
            if ((u16)parts[part].frame == 3)
                parts[part].frame = 0;
        }
        if (data_060AEA96 > 0)
            parts[part].hidden = 0;
        else if (data_060AEA96 < 0) {
            parts[part].step++;
            parts[part].hidden = 0;
            parts[part].model = 30;
            parts[part].frame = 0;
        } else
            parts[part].hidden = -1;
    } else if (!(menu_frames & 7))
        parts[part].frame ^= 1;
}

void part_briefing_map(s16 part)
{
    s32 values[6];

    values[0] = 0x1800000;
    values[1] = 0x1800000;
    values[2] = 0x3000000;
    values[3] = 0x2000000;
    values[4] = 0x1000000;
    values[5] = 0x4800000;
    if (parts[part].flags > 0) {
        parts[part].flags |= -0x7800;
        parts[part].position.x = 0;
        parts[part].position.y = 0;
        parts[part].position.z = values[stage];
        parts[part].turn_order = 2;
        parts[part].model = stage + 16;
    }
    parts[part].angle.y += 128;
}

void part_briefing_target(s16 part)
{
    s16 values[24];
    s16 step2;

    values[0] = 24;
    values[1] = 25;
    values[2] = 26;
    values[3] = 27;
    values[4] = 28;
    values[5] = 34;
    values[6] = 35;
    values[8] = 0;
    values[9] = 0;
    values[10] = 0;
    values[11] = 0;
    values[12] = 5;
    values[13] = 0;
    values[14] = 5;
    values[16] = -0x2000;
    values[17] = -0x2000;
    values[18] = -0x7000;
    values[19] = 0;
    values[20] = 0x4000;
    values[21] = 0x5800;
    values[22] = -0x8000;
    if (parts[part].flags > 0) {
        parts[part].flags |= -0x8000;
        parts[part].position.x = 0;
        parts[part].position.y = 0x800000;
        parts[part].position.z = 0x2000000;
        parts[part].scale.y = 0;
        parts[part].turn_order = 4;
        parts[part].angle.x = -2048;
        parts[part].angle.y = values[stage + 16];
        parts[part].model = values[stage];
        data_06014F82 = part;
        parts[part].work[0] = 0;
        parts[part].work[1] = 0;
        parts[part].work[2] = 0;
        parts[part].work[3] = 0;
        parts[part].work[7] = 0;
    }
    step2 = parts[part].step;
    switch (step2) {
    case 0:
        parts[part].scale.y = parts[part].work[0] * 1024;
        parts[part].work[0]++;
        if (parts[part].work[0] > 64) {
            parts[part].step++;
            parts[part].work[0] = 0;
        }
        break;
    case 1:
        if (data_06014F84) {
            if (data_06014F84 > 0) {
                if (parts[part].work[1] <= 511)
                    parts[part].work[1] += 128;
            } else if (parts[part].work[1] > -512)
                parts[part].work[1] -= 128;
            parts[part].work[7] = 256;
        } else if (parts[part].work[1] > 0) {
            parts[part].work[1] -= 128;
            if (parts[part].work[1] < 0)
                parts[part].work[1] = 0;
        } else {
            parts[part].work[1] += 128;
            if (parts[part].work[1] > 0)
                parts[part].work[1] = 0;
        }
        if (data_06014F86) {
            if (data_06014F86 > 0) {
                if (parts[part].work[2] < values[stage + 8]) {
                    parts[part].step = 2;
                    parts[part].work[0] = 0;
                    parts[part].work[2]++;
                    parts[part].work[4] = 1;
                }
            } else if (parts[part].work[2] > 0) {
                parts[part].step = 2;
                parts[part].work[0] = 0;
                parts[part].work[2]--;
                parts[part].work[4] = -1;
            }
            parts[part].work[7] = 256;
        }
        if (data_06014F88[0]) {
            if (data_06014F88[0] > 0) {
                if (parts[part].work[3] <= 63)
                    parts[part].work[3]++;
            } else if (parts[part].work[3] > 0)
                parts[part].work[3]--;
            parts[part].work[7] = 256;
        }
        if (!parts[part].work[7])
            parts[part].angle.y += 64;
        else {
            parts[part].angle.y += parts[part].work[1];
            parts[part].position.z = 0x2000000 - slMulFX(parts[part].work[3] * 1024, 0x2000000);
            parts[part].work[7]--;
        }
        break;
    case 2:
        if (parts[part].work[4] > 0)
            parts[part].position.y = slMulFX(slSin((s16)(parts[part].work[0] * 1024)), -0x1800000) + 0x800000;
        else
            parts[part].position.y = slMulFX(slSin((s16)(parts[part].work[0] * 1024)), 0x1800000) + 0x800000;
        parts[part].work[0]++;
        if (parts[part].work[0] > 16) {
            parts[part].frame = parts[part].work[2];
            data_06014F8C = parts[part].work[2];
            parts[part].step++;
            parts[part].work[0] = 0;
            parts[part].angle.y = values[stage + 16];
            parts[part].position.z = 0x2000000;
        }
        break;
    case 3:
        if (parts[part].work[4] > 0)
            parts[part].position.y = slMulFX(slCos((s16)(parts[part].work[0] * 1024)), 0x1800000) + 0x800000;
        else
            parts[part].position.y = slMulFX(slCos((s16)(parts[part].work[0] * 1024)), -0x1800000) + 0x800000;
        parts[part].work[0]++;
        if (parts[part].work[0] > 16) {
            parts[part].step = 1;
            parts[part].work[1] = 0;
            parts[part].work[3] = 0;
        }
        break;
    }
}

void part_briefing_mark(s16 number)
{
    s16 marks[6][4] = {{25, 208, 18, 208}, {25, 208, 19, 208}, {24, 208, 20, 208}, {25, 208, 21, 208}, {24, 208, 22, 208}, {41, 0, 23, 208}};
    s8 after;
    s16 kind;

    after = parts[number].after;
    if (parts[number].flags > 0) {
        parts[number].flags |= -32640;
        parts[number].draw_flags |= 257;
        if (stage == 4 || stage == 6) {
            parts[number].position.x = parts[number].position.x - 0x10000000 >> 3;
            parts[number].position.y = -(parts[number].position.y >> 3);
            parts[number].position.z = parts[number].position.z - 0x10000000 >> 3;
        } else {
            parts[number].position.x = parts[number].position.x - 0x10000000 >> 4;
            parts[number].position.y = -(parts[number].position.y >> 4);
            parts[number].position.z = parts[number].position.z - 0x10000000 >> 4;
        }
        kind = parts[number].argument & 0xFFF;
        if (kind == 5)
            parts[number].flags &= -129;
        parts[number].turn_order = 2;
        parts[number].model = marks[kind][0];
        parts[number].color = marks[kind][1];
        parts[number].parent = data_06014F83;
        parts[after].flags |= 128;
        parts[after].draw_flags |= 0;
        parts[after].position.x = (parts[after].position.z = 0);
        parts[after].position.y = -0x400000;
        parts[after].sprite_scale = 0x20000;
        parts[after].turn_order = 2;
        parts[after].model = marks[kind][2];
        parts[after].color = marks[kind][3];
    }
    if (data_06014F8C == (s16)(parts[number].argument >> 12)) {
        parts[number].hidden = 0;
        parts[after].hidden = 0;
    } else {
        parts[number].hidden = -1;
        parts[after].hidden = -1;
    }
}

void part_navigator_names(s16 number)
{
    s32 i, y, part;

    if (parts[number].flags > 0) {
        parts[number].flags |= -32640;
        parts[number].draw_flags |= 768;
        i = 0;
        y = -0x300000;
        for (part = number; part >= 0;) {
            parts[part].flags |= 128;
            parts[part].draw_flags |= -0x7C80;
            parts[part].position.x = -0x700000;
            parts[part].position.y = y;
            parts[part].position.z = (data_060FFC68 >> 1) | 1;
            if (navigators_cleared[i])
                parts[part].model = i + 34;
            else
                parts[part].model = 41;
            if ((*((Menu *)(&data_06014F7C))).choice != i)
                parts[part].color = 0x40E0;
            else
                parts[part].color = 224;
            y += 0x140000;
            i++;
            part = parts[part].after;
            parts[number].work[0] = -1;
        }
    }
    part = number;
    for (i = 0; i <= 6; i++) {
        if ((*((Menu *)(&data_06014F7C))).choice != i)
            parts[part].color = 0x40E0;
        else
            parts[part].color = 224;
        part = parts[part].after;
    }
    if ((*((Menu *)(&data_06014F7C))).choice != parts[number].work[0]) {
        parts[number].step = 1;
        parts[number].work[0] = (*((Menu *)(&data_06014F7C))).choice;
        parts[number].work[1] = 0x4000;
    }
    if (parts[number].step) {
        data_060FFD34 = -slMulFX(-0xC00000, slSin(parts[number].work[1]));
        parts[number].work[1] -= 1024;
        if (parts[number].work[1] < 0)
            parts[number].step = 0;
    }
}
