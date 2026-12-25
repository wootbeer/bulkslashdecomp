/* Select */
#include "menu.h"

extern u8 data_060B0000[], WORK_RAM_LOW[], stage_cleared[], data_06028BC0[];
extern s8 data_060FFC12, data_06014F83;
extern s32 data_060FFC3C, data_060FFC68;
extern s16 last_stage, next_program, select_result, stage, briefing_wait[], menu_frames, data_06014F82, data_06014F84, data_06014F86;
extern s16 data_06014F88, data_06014F8C, data_06014F96;
extern u16 navigators_cleared_count, navigator;
extern Part parts[64];
extern void menu_frame(), memcpy(), init_stage_menu(), slSynch(), slTVOn(), stage_menu_step();
extern s32 music_fade_out(), music_play(), navigator_menu(), sound_reset_requests(), stage_menu(), slMulFX(), slCos(), slSin(), voice_close();
extern s32 briefing(), soft_reset_asked(), start_color_offset_fade();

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

void put_letter(s32 letter, s16 *where)
{
    s8 value;

    value = letter - 32;
    *where = (s8)value | (data_06014F96 * 0x1000) | 2048;
}

void end_stage_menu(void)
{
    s32 i;

    i = 0;
    do {
        i++;
        menu_frame();
    } while (i <= 31);
    if ((s16)navigator >= 0)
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
