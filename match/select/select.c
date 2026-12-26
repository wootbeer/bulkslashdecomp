/* Select */
#include "menu.h"

extern u8 textures[], WORK_RAM_LOW[], stage_cleared[], briefing_mark_places[], navigators_cleared[], VDP2_VRAM[];
extern s8 SynchConst, stage_low, briefing_target_low, navigator_data_0[], navigator_words_0[], navigator_data_1[], navigator_words_1[];
extern s8 navigator_data_2[], navigator_words_2[], navigator_data_3[], navigator_words_3[], navigator_data_4[], navigator_words_4[];
extern s8 navigator_data_5[], navigator_words_5[], navigator_data_6[], navigator_words_6[];
extern s32 texture_list, MsScreenDist, VDP2_SCYIN0, animation_data, animation_to, VDP2_SCXIN0, VDP2_SCXIN1, VDP2_SCYIN1;
extern s16 last_stage, next_program, select_result, stage, menu_frames, briefing_wait[], briefing_target, briefing_target_turning;
extern s16 briefing_target_height, briefing_target_steps, briefing_room, briefing_lines_wanted, briefing_time, navigator;
extern u16 navigators_cleared_count, navigator_levels[], stages_cleared;
extern Part parts[64];
extern SelectMenu menu_state;
extern StageGroup stage_groups[];
extern void select_loop(), menu_frame(), memcpy(), slBack1ColSet(), slCharNbg0(), slCharNbg1(), slColRate(), slColorCalc(), slColorCalcOn();
extern void slLight(), slMapNbg0(), slMapNbg1(), slPageNbg0(), slPageNbg1(), slPerspective(), slPlaneNbg0(), slPlaneNbg1(), slPriority();
extern void slRotY(), slRotZ(), slScrTransparent(), slSetScrTVMode(), slSpriteCCalcCond(), slSpriteCCalcNum(), slSpriteColMode(), slSpriteType();
extern void slSynch(), slTVOff(), slVRAMMode(), slZdspLevel(), slTVOn();
extern s32 music_fade_out(), music_play(), navigator_menu(), sound_reset_requests(), stage_menu(), slMulFX(), slCos(), slSin(), fill_text();
extern s32 clear_screens(), color_fade_task(), load_animation(), new_part(), put_picture_row(), send_palettes(), slCalcPoint(), slDynamicFrame();
extern s32 slPopMatrix(), slPushUnitMatrix(), slScrAutoDisp(), start_animation(), start_color_fade(), voice_open(), read_menu_pad(), sound_play();
extern s32 start_color_offset_fade(), voice_play(), voice_close(), briefing(), soft_reset_asked();

void select_main(void)
{
    select_loop();
}

void select_loop(void)
{
    texture_list = textures;
    SynchConst = 1;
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

void select_main_2(void)
{
    select_main();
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
        z2 = (MsScreenDist >> 1) | 1;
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
            parts[part].position.z = (MsScreenDist >> 1) | 1;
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

void part_stage_globe(s16 number)
{
    s16 angles[2][3] = {{0x1000, 0x2000, -512}, {1024, 0, -384}};
    s16 speeds[2] = {256, -384};
    s16 places[6] = {0, 0x5555, -0x5556, 0x38E3, 0x78E3, -0x31C8};
    s16 turns[6] = {224, 192, -160, -192, 224, -160};
    s32 part, i, globe;

    if (parts[number].flags > 0) {
        parts[number].flags |= -0x8000;
        part = number;
        globe = 0;
        for (i = 0; i <= 1; i++) {
            parts[part].draw_flags |= -32640;
            parts[part].model = 7;
            if (menu_state.step == i)
                parts[part].frame = 0;
            else
                parts[part].frame = 1;
            parts[part].turn_order = 15;
            parts[part].angle.x = angles[globe][0];
            parts[part].angle.y = angles[globe][1];
            parts[part].angle.z = angles[globe][2];
            parts[part].scale.x = (parts[part].scale.z = 0);
            parts[part].work[1] = globe;
            globe++;
            part = parts[part].after;
        }
        if (menu_state.step <= 1)
            for (i = 0; i <= 5; i++) {
                parts[part].turn_order = 2;
                parts[part].model = i;
                parts[part].work[0] = i;
                if (i <= 2) {
                    parts[part].parent = 0;
                    parts[part].work[7] = number;
                } else {
                    parts[part].parent = 1;
                    parts[part].work[7] = parts[number].after;
                }
                if (stage_cleared[i])
                    parts[part].hidden = -1;
                part = parts[part].after;
            }
        else {
            parts[part].draw_flags |= -32640;
            parts[part].position.x = (parts[part].position.y = 0);
            parts[part].position.z = 0x1000000;
            parts[part].scale.x = (parts[part].scale.y = (parts[part].scale.z = 0));
            parts[part].turn_order = 2;
            parts[part].model = 6;
            parts[part].work[0] = 0;
            part = parts[part].after;
            for (i = 0; i <= 4; i++) {
                parts[part].hidden = -1;
                part = parts[part].after;
            }
        }
        parts[part].flags |= 192;
        parts[part].draw_flags |= 384;
        parts[part].position.x = (parts[part].position.y = (parts[part].position.z = 0));
        parts[part].offset.x = 0x400000;
        parts[part].hidden = -1;
        if (menu_state.step <= 1)
            parts[part].parent = stage_low + 2;
        else
            parts[part].parent = 2;
        parts[part].color = 192;
        parts[number].step = 0;
        parts[number].work[0] = 0;
        parts[number].work[3] = 8;
    }
    switch (parts[number].step) {
    case 0:
        if (menu_state.step <= 1) {
            part = number;
            for (i = 0; i <= 1; i++) {
                parts[part].angle.y += speeds[parts[part].work[1]];
                parts[part].scale.x = (parts[part].scale.z = slMulFX(parts[number].work[0] * 1024, parts[part].work[1] * 0x8000 + 0x10000));
                part = parts[part].after;
            }
            for (i = 0; i <= 5; i++) {
                parts[part].position.x = slMulFX(slCos(places[parts[part].work[0]]), slMulFX(0x800000, parts[parts[part].work[7]].scale.x));
                parts[part].position.y = 0;
                parts[part].position.z = slMulFX(slSin(places[parts[part].work[0]]), slMulFX(0x800000, parts[parts[part].work[7]].scale.x));
                part = parts[part].after;
            }
        } else {
            part = number;
            for (i = 0; i <= 1; i++)
                part = parts[part].after;
            parts[part].scale.x = (parts[part].scale.y = (parts[part].scale.z = slMulFX(parts[number].work[0] * 1024, 0x20000)));
        }
        if (++parts[number].work[0] == 64)
            if (menu_state.step <= 1) {
                parts[number].step++;
                parts[number].work[0] = 0;
                if (!menu_state.step) {
                    parts[number].work[1] = parts[number].angle.y;
                    menu_state.move = -1;
                } else {
                    parts[number].work[1] = parts[parts[number].after].angle.y;
                    menu_state.move = 1;
                }
            } else
                parts[number].step = 2;
        break;
    case 1:
        if (menu_state.step)
            i = parts[number].after;
        else
            i = number;
        if (menu_state.move > 0) {
            part = (u16)(places[stage] + parts[number].work[1] + 0x4000);
            parts[i].angle.y = parts[number].work[1] - slMulFX(parts[number].work[0] << 12, part);
        } else {
            part = (u16)(-places[stage] - parts[number].work[1] - 0x4000);
            parts[i].angle.y = parts[number].work[1] + slMulFX(parts[number].work[0] << 12, part);
        }
        if (++parts[number].work[0] > 16) {
            parts[number].work[1] = parts[i].angle.y;
            parts[number].step++;
            menu_state.move = 0;
        }
        break;
    case 2:
        if (menu_state.move) {
            parts[number].step = 1;
            parts[number].work[0] = 0;
            parts[number].work[2] = 1;
        }
        part = number;
        for (i = 0; i <= 7; i++)
            part = parts[part].after;
        parts[part].offset.y = slMulFX(slSin((s16)(menu_frames * 512)), 0x80000) + 0x380000;
        if (parts[number].work[3] && !(--parts[number].work[3])) {
            parts[part].hidden = 0;
            parts[part].model = stage + 9;
        }
        if (parts[number].step != 2) {
            parts[part].hidden = -1;
            if (menu_state.step <= 1)
                parts[part].parent = stage_low + 2;
            else
                parts[part].parent = 2;
            parts[number].work[3] = 8;
        }
        break;
    }
    part = parts[number].after;
    part = parts[part].after;
    for (i = 0; i <= 5; i++) {
        parts[part].angle.y += turns[parts[part].work[0]];
        part = parts[part].after;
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
        z = (MsScreenDist >> 1) | 1;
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
        parts[part].position.z = (MsScreenDist >> 1) | 1;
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
            parts[part].position.z = (MsScreenDist >> 1) | 1;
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
        briefing_target = part;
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
        if (briefing_target_turning) {
            if (briefing_target_turning > 0) {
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
        if (briefing_target_height) {
            if (briefing_target_height > 0) {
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
        if (briefing_target_steps) {
            if (briefing_target_steps > 0) {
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
            briefing_room = parts[part].work[2];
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

    memcpy(values, briefing_mark_places, 48);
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
        parts[part2].parent = briefing_target_low;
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
    if (briefing_room == (s16)(parts[part2].argument >> 12)) {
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
        z = (MsScreenDist >> 1) | 1;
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
            parts[part].position.z = (MsScreenDist >> 1) | 1;
            if (i <= 6) {
                if (navigators_cleared[i])
                    parts[part].model = i + 34;
                else
                    parts[part].model = 41;
                if (menu_state.choice != i)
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
        if (menu_state.choice != i)
            parts[part].color |= 0x4000;
        else
            parts[part].color &= 0xBFFFU;
        part = parts[part].after;
    }
    if (menu_state.choice != parts[number].work[0] && menu_state.choice <= 6) {
        parts[number].step = 1;
        parts[number].work[0] = menu_state.choice;
        parts[number].work[1] = 0x4000;
    }
    if (parts[number].step) {
        VDP2_SCYIN0 = -slMulFX(-0xC00000, slSin(parts[number].work[1]));
        parts[number].work[1] -= 1024;
        if (parts[number].work[1] < 0)
            parts[number].step = 0;
    }
}

void put_letter(s32 letter, s16 *where)
{
    s8 value;

    value = letter - 32;
    *where = (s8)value | (briefing_lines_wanted * 0x1000) | 2048;
}

void type_text(s8 *text, u16 x, u16 y)
{
    s16 *to;
    s32 again;

    to = (s16 *)((x + menu_state.type_column) * 2);
    to += (y + menu_state.type_row) * 64 + 0x25E5E000 / 2;
    if (menu_state.type_frames <= 11)
        if (menu_state.type_frames & 1)
            put_letter(32, to);
        else
            put_letter(35, to);
    else {
        put_letter(text[menu_state.type_at], to);
        menu_state.type_column++;
        menu_state.type_at++;
        do {
            again = 0;
            if (text[menu_state.type_at] == '$') {
                menu_state.type_at++;
                menu_state.type_color = text[menu_state.type_at] - '0';
                menu_state.type_at++;
                again = 1;
            }
            if (text[menu_state.type_at] == '/') {
                menu_state.type_column = 0;
                menu_state.type_row++;
                menu_state.type_at++;
                again = 1;
            }
        } while (again);
        if (!text[menu_state.type_at])
            menu_state.typing = 0;
        else {
            to = (s16 *)((x + menu_state.type_column) * 2);
            to = (y + menu_state.type_row) * 64 + 0x25E5E000 / 2 + to;
            put_letter(35, to);
        }
    }
    menu_state.type_frames++;
}

void part_navigator_data(s16 number)
{
    s8 *pair1[2] = {navigator_data_0, navigator_words_0};
    s8 *pair2[2] = {navigator_data_1, navigator_words_1};
    s8 *pair3[2] = {navigator_data_2, navigator_words_2};
    s8 *pair4[2] = {navigator_data_3, navigator_words_3};
    s8 *pair5[2] = {navigator_data_4, navigator_words_4};
    s8 *pair6[2] = {navigator_data_5, navigator_words_5};
    s8 *pair7[2] = {navigator_data_6, navigator_words_6};
    s8 *texts[7][2] = {{pair1[0], pair1[1]}, {pair2[0], pair2[1]}, {pair3[0], pair3[1]}, {pair4[0], pair4[1]}, {pair5[0], pair5[1]}, {pair6[0], pair6[1]}, {pair7[0], pair7[1]}};

    if (parts[number].flags > 0) {
        parts[number].flags |= -32640;
        parts[number].draw_flags |= 768;
        parts[number].position.x = -0x100000;
        parts[number].position.y = 0x500000;
        parts[number].position.z = (MsScreenDist >> 1) | 1;
        parts[number].model = 44;
        parts[number].color = 144;
        parts[number].work[4] = 8;
        parts[number].work[7] = -1;
    }
    if (parts[number].work[4]) {
        parts[number].work[4]--;
        parts[number].sprite_scale = parts[number].work[4] * 0x4000 + 0x10000;
    }
    if (menu_state.choice != parts[number].work[7] && menu_state.choice <= 6) {
        menu_state.typing = 1;
        menu_state.type_column = 0;
        menu_state.type_row = 0;
        menu_state.type_frames = 0;
        menu_state.type_at = 0;
        menu_state.type_color = 0;
        parts[number].work[0] = 2;
        parts[number].work[4] = 8;
        fill_text(0x25E5E000, 64, 64, 2048);
        parts[number].work[7] = menu_state.choice;
        parts[number].frame = navigator_levels[parts[number].work[7]] >> 13;
    }
    if (menu_frames & 1)
        if (parts[number].work[0] != 0) {
            if (parts[number].work[0] == 2)
                type_text(texts[parts[number].work[7]][0], 11, 4);
            else
                type_text(texts[parts[number].work[7]][1], 27, 22);
            if (!menu_state.typing && --parts[number].work[0]) {
                menu_state.typing = 1;
                menu_state.type_column = 0;
                menu_state.type_row = 0;
                menu_state.type_frames = 0;
                menu_state.type_at = 0;
                menu_state.type_color = 0;
            }
        }
}

void init_stage_menu(void)
{
    s16 last;
    Vector place, light;

    slTVOff();
    slSynch();
    clear_screens();
    slSetScrTVMode(0);
    slDynamicFrame(1);
    slVRAMMode(3);
    slCharNbg0(0, 0);
    slPageNbg0(VDP2_VRAM, 0, 0xC000);
    slMapNbg0(0x25E0E000, 0x25E0E000, 0x25E0E000, 0x25E0E000);
    slPlaneNbg0(0);
    slCharNbg1(16, 0);
    slPageNbg1(0x25E20000, 0, 0xC000);
    slMapNbg1(0x25E3E000, 0x25E3E000, 0x25E3E000, 0x25E3E000);
    slPlaneNbg1(0);
    slScrTransparent(0);
    slSpriteCCalcCond(0);
    slSpriteCCalcNum(3);
    slColorCalc(64);
    slColorCalcOn(64);
    slPriority(1, 2);
    slPriority(0, 1);
    slPriority(-7, 3);
    slPriority(-8, 4);
    slColRate(-7, 4);
    slColRate(-8, 8);
    slSpriteType(2);
    slSpriteColMode(1);
    slBack1ColSet(0x25E7FFFE, 0x8000);
    slPerspective(0x4000);
    slZdspLevel(1);
    slPushUnitMatrix();
    slRotY(-0x3000);
    slRotZ(-0x1000);
    slCalcPoint(0x10000, 0, 0, &light);
    slPopMatrix();
    slLight(&light);
    start_color_fade(1, 0, 0x1000, 2048, 0, 0);
    color_fade_task();
    send_palettes();
    VDP2_SCXIN0 = (VDP2_SCYIN0 = (VDP2_SCXIN1 = (VDP2_SCYIN1 = 0)));
    select_result = 0;
    place.x = 0;
    place.y = 0;
    place.z = 0x2000000;
    new_part(0, &place, 0, 0);
    new_part(1, &place, 0, 0);
    place.z = 0x1800000;
    menu_state.choice = new_part(2, &place, 0, 0);
    menu_state.wait = 64;
    menu_state.step = stages_cleared / 3;
    if (stage < 0)
        stage = 0;
    while (stage_cleared[stage]) {
        stage++;
        if (stage > stage_groups[menu_state.step].last)
            stage = stage_groups[menu_state.step].first;
    }
    menu_state.move = 1;
    animation_data = 0x28A000;
    animation_to = VDP2_VRAM;
    briefing_time = 3600;
    if (navigator >= 0) {
        voice_open("VCDM.DAT");
        put_picture_row(0x25E0E000, 28, 40, 0);
        start_animation(navigator);
        load_animation(navigator, 0);
        slScrAutoDisp(3);
        start_color_fade(1, navigator * 16, 0x1000, 16, 0, 0);
    } else
        slScrAutoDisp(0x10002);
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

    if (menu_state.wait) {
        if (!(--menu_state.wait)) {
            start_color_offset_fade(0, 3, 256, &normal, &dark);
            menu_state.time = times[navigator];
            menu_state.frame = 0;
            voice_play(navigator * 8 + 1, 0);
        }
    } else if (!(menu_frames & 3)) {
        if (navigator >= 0)
            if (menu_state.time) {
                load_animation(navigator, menu_state.frame++);
                if (menu_state.frame == 12)
                    menu_state.frame = 1;
                menu_state.time--;
            } else if (menu_state.frame != 1 && menu_state.frame != 9) {
                load_animation(navigator, menu_state.frame++);
                if (menu_state.frame == 12)
                    menu_state.frame = 1;
            }
        if (!menu_state.move) {
            pad = read_menu_pad();
            if (0xA000 != (pad & 0xA000)) {
                before = stage;
                do {
                    stage++;
                    if (stage > stage_groups[menu_state.step].last)
                        stage = stage_groups[menu_state.step].first;
                } while (stage_cleared[stage]);
                if (stage != before) {
                    sound_play(0);
                    menu_state.move = 1;
                }
            }
            if (0x5000 != (pad & 0x5000)) {
                before = stage;
                do {
                    stage--;
                    if (stage < stage_groups[menu_state.step].first)
                        stage = stage_groups[menu_state.step].last;
                } while (stage_cleared[stage]);
                if (stage != before) {
                    sound_play(0);
                    menu_state.move = -1;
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
