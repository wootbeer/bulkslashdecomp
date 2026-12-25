/* Select */
#include "menu.h"

typedef struct { s16 step, move, choice, part, silent, time, frame, wait, typing, type_frames, type_at, type_column, type_row, type_color, briefing_frame, briefing_wait; } SelectMenu;
typedef struct { s16 f0; s16 f2; } Of_stage_groups;
typedef struct { s16 first, last; } StageGroup;
extern u8 data_060B0000[], WORK_RAM_LOW[], stage_cleared[], data_06028BC0[], navigators_cleared[];
extern s8 data_060FFC12, data_06014F83;
extern s32 data_060FFC3C, data_060FFC68, data_060FFD34;
extern s16 last_stage, next_program, select_result, stage, briefing_wait[], menu_frames, data_06014F82, data_06014F84, data_06014F86;
extern s16 data_06014F88, data_06014F8C, data_06014F80, data_06014F96, data_06014F94, data_06014F92, data_06014F90, data_06014F8E, data_06014F7E;
extern s16 navigator;
extern u16 navigators_cleared_count;
extern Part parts[64];
extern SelectMenu data_06014F7C;
extern StageGroup stage_groups[];
extern void menu_frame(), memcpy(), free(), init_stage_menu(), slSynch(), slTVOn();
extern s32 music_fade_out(), music_play(), navigator_menu(), sound_reset_requests(), stage_menu(), slMulFX(), slCos(), slSin(), load_animation();
extern s32 read_menu_pad(), sound_play(), start_color_offset_fade(), voice_play(), voice_close(), briefing(), soft_reset_asked();

void select_loop(void)
{
    data_060FFC3C = data_060B0000;
    data_060FFC12 = 1;
    sound_reset_requests();
    music_play(0);
    if (navigators_cleared_count && last_stage < 0)
        navigator_menu();
    else
        stage_menu();
    if (select_result < 0)
        next_program = -1;
    else
        next_program = 0;
    music_fade_out(0);
    menu_frame();
    menu_frame();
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
        if (last_stage < 0)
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

void color_stage_name(s16 number)
{
    if (stage_cleared[(u8)parts[number].index])
        parts[number].color = 2224;
    else if ((u8)parts[number].index == stage)
        parts[number].color = 144;
    else
        parts[number].color = 2208;
}

void part_stage_list(s16 number)
{
    s32 i, y, part;

    if (parts[number].flags > 0) {
        parts[number].flags |= -0x8000;
        i = 0;
        for (part = number, y = -0x300000; part >= 0; part = parts[part].after) {
            parts[part].flags |= 192;
            parts[part].draw_flags |= -0x7C80;
            parts[part].position.x = -0x1000000;
            parts[part].position.y = y;
            parts[part].position.z = (data_060FFC68 >> 1) | 1;
            parts[part].model = i + 1;
            color_stage_name((s16)part);
            parts[part].work[0] = i * 4 * 2 + 16;
            y += 0x100000;
            i++;
        }
    }
    for (part = number; part >= 0; part = parts[part].after) {
        if (parts[part].work[0]) {
            if (parts[part].work[0] <= 15)
                parts[part].position.x = slMulFX(parts[part].work[0] << 12, -0x400000) - 0x700000;
            parts[part].work[0]--;
        }
        color_stage_name((s16)part);
    }
}

void part_briefing_title(s16 number)
{
    s16 second[8] = {0, 0, 0, 0, 1, 0, 1};
    s32 z;
    s8 part;

    if (parts[number].flags > 0) {
        parts[number].flags |= -32640;
        parts[number].draw_flags |= 768;
        parts[number].position.x = -0x200000;
        z = (data_060FFC68 >> 1) | 1;
        parts[number].position.z = z;
        parts[number].model = 16;
        parts[number].color = 0x4080;
        part = parts[number].after;
        parts[part].flags |= 128;
        parts[part].draw_flags |= 768;
        parts[part].position.x = 0x800000;
        parts[part].position.z = 0;
        parts[part].position.y = 0;
        parts[part].model = 43;
        parts[part].color = 0x4080;
        part = parts[part].after;
        if (second[stage]) {
            parts[part].flags |= 128;
            parts[part].draw_flags |= -0x7C80;
            parts[part].position.x = 0x640000;
            parts[part].position.y = 0x200000;
            parts[part].position.z = z;
            parts[part].model = 17;
            parts[part].color = 0x4080;
        } else
            parts[part].hidden = -1;
        parts[number].work[0] = 32;
    }
    if (!parts[number].step) {
        parts[number].position.y = slMulFX(parts[number].work[0] * 512 << 2, 0x200000) + 0x600000;
        if (!(--parts[number].work[0]))
            parts[number].step++;
    }
}

void part_briefing_arrow(s16 part)
{
    if (parts[part].flags > 0) {
        parts[part].flags |= -32640;
        parts[part].draw_flags |= 768;
        parts[part].position.x = -0x400000;
        parts[part].position.y = -0x80000;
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
        if (briefing_wait[0] > 0)
            parts[part].hidden = 0;
        else if (briefing_wait[0] < 0) {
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

    values[0] = 0x2000000;
    values[1] = 0x2000000;
    values[2] = 0x4800000;
    values[3] = 0x2800000;
    values[4] = 0x1800000;
    values[5] = 0x6800000;
    if (parts[part].flags > 0) {
        parts[part].flags |= -0x7800;
        parts[part].position.x = 0;
        parts[part].position.y = 0;
        if (stage != 6) {
            parts[part].turn_order = 2;
            parts[part].model = stage + 16;
            parts[part].position.z = values[stage];
        } else {
            parts[part].flags |= 128;
            parts[part].draw_flags |= 768;
            parts[part].model = 47;
            parts[part].color = 0x4090;
            parts[part].position.z = (data_060FFC68 >> 1) | 1;
        }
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
        if (data_06014F88) {
            if (data_06014F88 > 0) {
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
            parts[part].position.y = slMulFX(slSin((s16)(parts[part].work[0] * 1024)), -0x2800000) + 0x800000;
        else
            parts[part].position.y = slMulFX(slSin((s16)(parts[part].work[0] * 1024)), 0x2800000) + 0x800000;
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

void part_briefing_mark(s16 part2)
{
    s16 values[6][4];
    s8 part;
    s32 index;

    memcpy(values, data_06028BC0, 48);
    part = parts[part2].after;
    if (parts[part2].flags > 0) {
        parts[part2].flags |= -32640;
        parts[part2].draw_flags |= 257;
        if (stage == 4 || stage == 6) {
            parts[part2].position.x = parts[part2].position.x - 0x10000000 >> 3;
            parts[part2].position.y = -(parts[part2].position.y >> 3);
            parts[part2].position.z = parts[part2].position.z - 0x10000000 >> 3;
        } else {
            parts[part2].position.x = parts[part2].position.x - 0x10000000 >> 4;
            parts[part2].position.y = -(parts[part2].position.y >> 4);
            parts[part2].position.z = parts[part2].position.z - 0x10000000 >> 4;
        }
        index = parts[part2].argument & 4095;
        if (index == 5)
            parts[part2].flags &= -129;
        parts[part2].turn_order = 2;
        parts[part2].model = values[index][0];
        parts[part2].color = values[index][1];
        parts[part2].parent = data_06014F83;
        parts[part].flags |= 128;
        parts[part].draw_flags = parts[part].draw_flags;
        parts[part].position.z = 0;
        parts[part].position.x = 0;
        if ((parts[part2].argument & 4095) != 5)
            parts[part].position.y = -0x400000;
        else
            parts[part].position.y = -0x300000;
        parts[part].sprite_scale = 0x20000;
        parts[part].turn_order = 2;
        parts[part].model = values[index][2];
        parts[part].color = values[index][3];
    }
    if (data_06014F8C == (s16)(parts[part2].argument >> 12)) {
        parts[part2].hidden = 0;
        parts[part].hidden = 0;
    } else {
        parts[part2].hidden = -1;
        parts[part].hidden = -1;
    }
}

void part_navigator_head(s16 number)
{
    s32 z;
    s8 part;

    if (parts[number].flags > 0) {
        parts[number].flags |= -32640;
        parts[number].draw_flags |= 768;
        parts[number].position.y = -0x5C0000;
        z = (data_060FFC68 >> 1) | 1;
        parts[number].position.z = z;
        parts[number].model = 32;
        parts[number].color = 208;
        part = parts[number].after;
        parts[part].flags |= 128;
        parts[part].draw_flags |= -0x7C80;
        parts[part].position.y = -0x5C0000;
        parts[part].position.z = z;
        parts[part].model = 33;
        parts[part].color = 208;
        part = parts[part].after;
        parts[part].position.x = 0;
        parts[part].position.z = z;
        parts[part].flags |= 192;
        parts[part].draw_flags |= -32640;
        parts[part].model = 42;
        parts[part].color = 128;
        parts[number].work[0] = 32;
    }
    if (!parts[number].step) {
        parts[number].position.x = slMulFX(parts[number].work[0] * 512 << 2, 0x1400000) - 0x500000;
        part = parts[number].after;
        parts[part].position.x = slMulFX(parts[number].work[0] * 512 << 2, -0x1400000) + 0x580000;
        part = parts[part].after;
        parts[part].position.y = slMulFX(parts[number].work[0] * 512 << 2, 0x200000) + 0x600000;
        if (!(--parts[number].work[0]))
            parts[number].step++;
    }
}

void part_navigator_names(s16 number)
{
    s32 i, y, part;

    if (parts[number].flags > 0) {
        parts[number].flags |= -32640;
        parts[number].draw_flags |= 768;
        i = 0;
        y = -0x400000;
        for (part = number; part >= 0;) {
            parts[part].flags |= 128;
            parts[part].draw_flags |= -0x7C80;
            parts[part].position.x = -0x700000;
            parts[part].position.y = y;
            parts[part].position.z = (data_060FFC68 >> 1) | 1;
            if (i <= 6) {
                if (navigators_cleared[i])
                    parts[part].model = i + 34;
                else
                    parts[part].model = 41;
                if (data_06014F7C.choice != i)
                    parts[part].color = 0x40E0;
                else
                    parts[part].color = 224;
            } else {
                parts[part].model = 48;
                parts[part].color = 0x40F0;
            }
            i++;
            if (i <= 6)
                y += 0x140000;
            else
                y += 0x1C0000;
            part = parts[part].after;
            parts[number].work[0] = -1;
        }
    }
    part = number;
    for (i = 0; i <= 7; i++) {
        if (data_06014F7C.choice != i)
            parts[part].color |= 0x4000;
        else
            parts[part].color &= 0xBFFFU;
        part = parts[part].after;
    }
    if (data_06014F7C.choice != parts[number].work[0] && data_06014F7C.choice <= 6) {
        parts[number].step = 1;
        parts[number].work[0] = data_06014F7C.choice;
        parts[number].work[1] = 0x4000;
    }
    if (parts[number].step) {
        data_060FFD34 = -slMulFX(-0xC00000, slSin(parts[number].work[1]));
        parts[number].work[1] -= 1024;
        if (parts[number].work[1] < 0)
            parts[number].step = 0;
    }
}

void put_letter(s32 letter, s16 *where)
{
    s8 value;

    value = letter - 32;
    *where = (s8)value | (data_06014F96 * 0x1000) | 2048;
}

void type_text(s8 *text, u16 x, u16 y)
{
    s16 *to;
    s32 again;

    to = (s16 *)((x + data_06014F7C.type_column) * 2);
    to += (y + data_06014F7C.type_row) * 64 + 0x25E5E000 / 2;
    if (data_06014F7C.type_frames <= 11)
        if (data_06014F7C.type_frames & 1)
            put_letter(32, to);
        else
            put_letter(35, to);
    else {
        put_letter(text[data_06014F7C.type_at], to);
        data_06014F7C.type_column++;
        data_06014F7C.type_at++;
        do {
            again = 0;
            if (text[data_06014F7C.type_at] == '$') {
                data_06014F7C.type_at++;
                data_06014F7C.type_color = text[data_06014F7C.type_at] - '0';
                data_06014F7C.type_at++;
                again = 1;
            }
            if (text[data_06014F7C.type_at] == '/') {
                data_06014F7C.type_column = 0;
                data_06014F7C.type_row++;
                data_06014F7C.type_at++;
                again = 1;
            }
        } while (again);
        if (!text[data_06014F7C.type_at])
            data_06014F7C.typing = 0;
        else {
            to = (s16 *)((x + data_06014F7C.type_column) * 2);
            to = (y + data_06014F7C.type_row) * 64 + 0x25E5E000 / 2 + to;
            put_letter(35, to);
        }
    }
    data_06014F7C.type_frames++;
}

void stage_menu_step(void)
{
    s32 unused[3];
    Vector black = {-256, -256, -256};
    Vector normal = {0, 0, 0};
    Vector dark = {-80, -80, -80};
    s16 times[8] = {23, 23, 26, 23, 20, 23, 23};
    s16 before, last;
    u16 pad;

    if (data_06014F7C.wait) {
        if (!(--data_06014F7C.wait)) {
            start_color_offset_fade(0, 3, 256, &normal, &dark);
            data_06014F7C.time = times[navigator];
            data_06014F7C.frame = 0;
            voice_play(navigator * 8 + 1, 0);
        }
    } else if (!(menu_frames & 3)) {
        if (navigator >= 0)
            if (data_06014F7C.time) {
                load_animation(navigator, data_06014F7C.frame++);
                if (data_06014F7C.frame == 12)
                    data_06014F7C.frame = 1;
                data_06014F7C.time--;
            } else if (data_06014F7C.frame != 1 && data_06014F7C.frame != 9) {
                load_animation(navigator, data_06014F7C.frame++);
                if (data_06014F7C.frame == 12)
                    data_06014F7C.frame = 1;
            }
        if (!data_06014F7C.move) {
            pad = read_menu_pad();
            if (0xA000 != (pad & 0xA000)) {
                before = stage;
                do {
                    stage++;
                    if (stage > stage_groups[data_06014F7C.step].last)
                        stage = stage_groups[data_06014F7C.step].first;
                } while (stage_cleared[stage]);
                if (stage != before) {
                    sound_play(0);
                    data_06014F7C.move = 1;
                }
            }
            if (0x5000 != (pad & 0x5000)) {
                before = stage;
                do {
                    stage--;
                    if (stage < stage_groups[data_06014F7C.step].first)
                        stage = stage_groups[data_06014F7C.step].last;
                } while (stage_cleared[stage]);
                if (stage != before) {
                    sound_play(0);
                    data_06014F7C.move = -1;
                }
            }
            if (!((pad >> 8) & 1) && last_stage < 0)
                select_result = -1;
            if (3584 != (pad & 3584)) {
                sound_play(1);
                select_result = 1;
            }
        }
    }
}

void end_stage_menu(void)
{
    s32 i;

    i = 0;
    do {
        i++;
        menu_frame();
    } while (i <= 31);
    if ((s16)(*((u16 *)(&navigator))) >= 0)
        voice_close();
}

s32 stage_menu(void)
{
    Vector value = {-256, -256, -256};
    Vector value2 = {0, 0, 0};
    Vector value3 = {-80, -80, -80};

    do {
        if (soft_reset_asked())
            break;
        init_stage_menu();
        start_color_offset_fade(0, 67, 16, &value, &value2);
        slSynch();
        slTVOn();
        slSynch();
        for (;;) {
            if (select_result)
                break;
            menu_frame();
            stage_menu_step();
            if (soft_reset_asked())
                select_result = -1;
        }
        start_color_offset_fade(0, 67, 16, &value2, &value);
        end_stage_menu();
        if (select_result < 0)
            break;
        briefing();
    } while (select_result < 0);
}
