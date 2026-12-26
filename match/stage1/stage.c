/* Stage */
#include "stage.h"

typedef struct Sprite { u8 pad[6]; u16 color; u8 pad2[22]; u16 depth; struct Sprite *next; } Sprite;
extern Sprite **sorted_sprites;
extern s16 far_fade_distance, debug_on, stage_fades[], room, room_shown, stage, view_distance, ear[], demo, demo_pads[], pad_now_copy;
extern s16 frame_count, continue_step[], continue_wait, message_wanted, bonus_step[], bonus_on;
extern u16 camera, camera_wanted, camera_asked, ground_color_low, ground_color_high, pad_before, pad_new, pad_new_copy, pad_now[], strength;
extern u16 button_down, button_up, button_up_2, button_robot_left, button_plane_left, button_plane_right[], button_robot_right[], button_down_2[];
extern s32 player_speed, player_fall_speed, score;
extern u8 VDP2_CCRSD[], demo_pads_file[];
extern Player player;
extern s8 object_destroyed[];
extern Camera cameras[4];
extern Bonus bonus;
extern void stage_loop(), slBack1ColSet(), start_masked_color_fade(), slLoadTranslate(), slRotY(), slRotZ(), slDMACopy(), slDMAWait();
extern s32 start_color_fade(), stop_color_fade(), new_object(), slCalcPoint(), slPopMatrix(), slPushUnitMatrix(), slDispSprite(), fill_text();
extern s32 say_line(), slLocate(), text_locate(), draw_score(), put_picture(), sound_play();

void stage_main(void)
{
    stage_loop();
}

void fade_far_sprites(void)
{
    s16 shades[32] = {2048, 2048, 2048, 2048, 2048, 2048, 4096, 4096, 4096, 4096, 4096, 4096, 6144, 6144, 6144, 6144, 6144, 8192, 8192, 8192, 8192, 8192, 10240, 10240, 10240, 10240, 10240, 12288, 12288, 12288, 12288, 12288};
    Sprite **list;
    Sprite *sprite;
    s16 *row;
    u16 i, shade;

    list = sorted_sprites;
    list += far_fade_distance;
    for (i = 0; i < 32; i += 16) {
        row = &shades[i];
        for (sprite = *(list++); sprite; sprite = sprite->next)
            sprite->color |= row[(sprite->depth >> 4) & 15];
    }
    shade = shades[31];
    for (i = 0; i < 4; i++) {
        for (sprite = *(list++); sprite; sprite = sprite->next)
            sprite->color |= shade;
    }
}

void slave_done(void)
{
    slave_steps++;
}

s32 show_time_bar(color)
    u16 color;
{
    if (debug_on)
        slBack1ColSet(0x25E3FFFE, color);
}

void init_stage_colors(void)
{
    s16 look[7][4] = {{28, 5649, 3080, 1024}, {27, 5392, 3080, 1024}, {24, 5136, 3080, 1024}, {26, 6165, 4364, 1536}, {31, 6679, 4878, 2048}, {26, 6165, 4364, 1536}, {24, 5136, 3080, 1024}};
    s16 colors[7][2] = {{0x7EB5, 0x3949}, {0, 0x2000}, {40, 74}, {0, 0}, {0, 0}, {0, 0}, {0, 0}};
    FIXED speeds[7][2] = {{0x10000, 0xC0000}, {0x10000, 0xC0000}, {0x10000, 0xC0000}, {0, 0}, {0x10000, 0xC0000}, {0x10000, 0xC0000}, {0x10000, 0xC0000}};
    s16 distances[7][2] = {{1408, 4}, {1792, 5}, {2048, 6}, {1536, 4}, {896, 2}, {1792, 5}, {1152, 3}};
    Vector unused;
    s16 *to;
    u16 i;

    camera = 0;
    camera_wanted = 0;
    camera_asked = 0;
    to = VDP2_CCRSD;
    for (i = 0; i < 4; i++)
        *(to--) = look[stage][i];
    ground_color_low = colors[stage][0];
    ground_color_high = colors[stage][1];
    view_distance = distances[stage][0];
    far_fade_distance = distances[stage][1];
    stage_fades[0] = start_color_fade(4, 414, 4510, 1, 0, 16);
    stage_fades[1] = start_color_fade(4, 430, 0x11AE, 1, 0, 16);
    stage_fades[2] = start_color_fade(4, 366, 0x116E, 1, 0, 16);
    stage_fades[3] = start_color_fade(4, 1090, 0x1442, 1, 0, 16);
    player_speed = speeds[stage][0];
    player_fall_speed = speeds[stage][1];
    room = 0;
    room_shown = -1;
}

void stop_stage_fades(void)
{
    s16 i, stage_fade;

    for (i = 0; i <= 3; i++) {
        stage_fade = stage_fades[i];
        if (stage_fade >= 0)
            stop_color_fade(stage_fade);
        stage_fades[i] = 0;
    }
}

void init_stage_effects(void)
{
    switch (stage) {
    case 0:
        start_color_fade(5, 0x16F3, 0x16F3, 6, 0, 4);
        break;
    case 1:
        start_masked_color_fade(1536, 0x1600, 144, 0, 8, 0x4000);
        start_masked_color_fade(1792, 0x1700, 64, 128, 4, 96);
        start_color_fade(5, 0x175B, 0x175B, 5, 0, 4);
        break;
    case 3:
        start_color_fade(5, 0x1633, 0x1633, 4, 0, -4);
        start_color_fade(5, 0x1643, 0x1643, 4, 0, -4);
        start_color_fade(5, 0x1653, 0x1653, 4, 0, -4);
        start_color_fade(5, 0x1663, 0x1663, 4, 0, -4);
        start_color_fade(5, 0x1673, 0x1673, 4, 0, -4);
        start_color_fade(5, 0x1683, 0x1683, 4, 0, -4);
        start_color_fade(5, 0x16A2, 0x16A2, 8, 0, -6);
        start_color_fade(5, 5810, 5810, 8, 0, -6);
        start_color_fade(5, 0x16C2, 0x16C2, 3, 0, -8);
        break;
    case 4:
        start_color_fade(5, 0x1727, 0x1727, 5, 0, 4);
        start_color_fade(5, 0x175B, 0x175B, 5, 0, 6);
        start_color_fade(4, 1582, 0x162E, 1, 0, 8);
        break;
    case 6:
        start_color_fade(0, 6000, 6000, 16, 0, 0);
        start_color_fade(5, 0x1712, 0x1712, 4, 0, -2);
        start_masked_color_fade(1792, 0x1700, 16, 0, 8, 0x1400);
        start_masked_color_fade(1872, 0x1750, 32, 0, 8, 0x1400);
        start_color_fade(4, 1554, 5650, 1, 0, 12);
        start_color_fade(4, 1653, 0x1675, 1, 0, 12);
        start_color_fade(4, 1682, 0x1692, 1, 0, 12);
        start_color_fade(5, 0x1632, 0x1632, 4, 0, 2);
        new_object(8, &player.position, 0, -1);
        new_object(9, &player.position, 0, -1);
        room = 0;
        object_destroyed[0] = 0;
        object_destroyed[1] = 0;
        break;
    }
}

void place_ear(void)
{
    Vector place;

    slPushUnitMatrix();
    slLoadTranslate(cameras[camera].position.x, cameras[camera].position.y, cameras[camera].position.z);
    slRotY((s16)(-cameras[camera].yaw));
    slRotZ((s16)(-0x8000 - cameras[camera].roll));
    slCalcPoint(cameras[camera].distance - 4587520, cameras[camera].height, 0, &place);
    ear[0] = (u32)place.x >> 16;
    ear[1] = (u32)place.y >> 16;
    ear[2] = (u32)place.z >> 16;
    slPopMatrix();
}

s32 demo_pad(frame)
    u16 frame;
{
    s16 *demo_pads_now;
    s32 result;
    u32 value;

    demo_pads_now = demo_pads;
    result = 0;
    if (frame <= 2047)
        if (demo > 0) {
            if (!(pad_new & 2048))
                result = 1;
            pad_now[0] = (value = demo_pads_now[frame]);
            pad_new = value | ~pad_before;
            pad_now_copy = value;
            pad_new_copy = pad_new;
        } else
            demo_pads_now[frame] = pad_now[0];
    return result;
}

void load_demo_pad(void)
{
    slDMACopy(demo_pads_file, demo_pads, 0x1000);
    slDMAWait();
}

void draw_pause_or_demo(which)
    s16 which;
{
    s32 values[4];
    s16 values2[6];
    s16 values3[6];

    values2[0] = 676;
    values2[1] = 128;
    values2[2] = 0x4180;
    values2[3] = 0;
    values2[4] = 2562;
    values3[0] = 660;
    values3[1] = 128;
    values3[2] = 0x4180;
    values3[3] = 0;
    values3[4] = 2562;
    values[0] = 0;
    values[1] = 0;
    values[2] = 0x460000;
    values[3] = 0xFFFF;
    if (!which)
        slDispSprite(values, values2, 0);
    else if (frame_count & 16)
        slDispSprite(values, values3, 0);
}

s32 reset_continue(which)
    s32 which;
{
    if (!which) {
        ((u16 *)continue_step)[0] = 0;
        ((u16 *)continue_step)[1] = (((u16 *)continue_step)[2] = (((u16 *)continue_step)[3] = (((u16 *)continue_step)[4] = 0)));
    } else {
        ((u16 *)continue_step)[0] = 0;
        ((u16 *)continue_step)[1] = 10;
        ((u16 *)continue_step)[2] = 1;
        ((u16 *)continue_step)[3] = 0;
        ((u16 *)continue_step)[4] = which;
    }
}

s32 continue_task(pad)
    u16 pad;
{
    s32 values[5];

    values[0] = 4;
    values[1] = 3;
    values[2] = 2;
    values[3] = 1;
    values[4] = 0;
    continue_step[3] = 0;
    if (continue_step[0])
        return continue_step[0];
    if (continue_wait) {
        continue_wait--;
        if (!continue_wait) {
            fill_text(text_locate(0, 0), 32, 40, 0);
            fill_text(slLocate(0, 80), 16, 40, 0);
            fill_text(slLocate(20, 64), 32, 20, 0);
            message_wanted = 7;
        }
        return continue_step[0];
    }
    if (continue_step[2] > 8 && continue_step[1] <= 8 && ~pad & 1792)
        continue_step[2] = 100;
    if (!((pad >> 11) & 1)) {
        continue_step[0] = 1;
        continue_step[3] = 1;
        say_line(8, 0);
        return continue_step[0];
    }
    if (continue_step[2] > 48) {
        continue_step[2] = 0;
        continue_step[3] = 1;
        continue_step[1]--;
        if (continue_step[1] >= 0) {
            message_wanted = 8;
            if (continue_step[1] & 1)
                say_line(7, values[(continue_step[1] & 14) / 2]);
        } else {
            message_wanted = 9;
            continue_step[0] = -1;
        }
    }
    continue_step[2]++;
    return continue_step[0];
}

void clear_bonus(void)
{
    fill_text(text_locate(12, 2), 20, 18, 0);
}

void split_digits(s32 number, s8 *where)
{
    s32 i, value, value2;

    *where = 0;
    for (i = 1; i <= 7; i++) {
        value = (u32)number / 10;
        value2 = number - value * 10;
        where[i] = value2;
        number = value;
    }
}

void draw_big_number(s16 *where, u8 *digits, u16 character)
{
    s16 *p;
    s16 value, i;
    u16 value2;
    s32 value3;

    value = 0;
    i = 7;
    do {
        if (digits[i] || value) {
            value2 = digits[i] + character;
            value++;
        } else
            value2 = character + 10;
        *where = value2;
        value3 = value2 + 16;
        p = where;
        p[64] = value3;
        where++;
        i--;
        if (!i)
            value++;
    } while (i >= 0);
}

s32 bonus_task(void)
{
    u8 digits[12];
    s32 n, to, shown, n_now;
    s16 most;

    n = bonus_step[0];
    n_now = n;
    if (n_now <= 15) {
        to = n_now;
        to--;
        shown = to << 10;
        shown += 0x25E5E000;
        to <<= 10;
        to += 0x25E78000;
        slDMACopy(shown, 0x060B8000, 1024);
        slDMACopy(0x060B8000, to, 1024);
        bonus_step[0]++;
        if (bonus_step[0] > 8) {
            bonus_step[0] = 16;
            bonus.count = 0;
            bonus.unknown_2 = 0;
        }
    } else
        switch (bonus_step[0] - 16) {
        case 0:
            if (!(bonus.unknown_2 & 3)) {
                switch (bonus.count) {
                case 0:
                    put_picture(text_locate(12, 4), 2, 10, 0x8C80);
                    break;
                case 1:
                    put_picture(text_locate(24, 4), 2, 2, (s16)(stage * 2) + 0x8CC0);
                    break;
                case 2:
                    put_picture(text_locate(20, 7), 2, 10, 0x8CA0);
                    break;
                case 3:
                    bonus_step[0]++;
                    bonus.count = -1;
                    break;
                }
                bonus.count++;
            }
            break;
        case 1:
            if (!bonus.count) {
                put_picture(text_locate(12, 10), 2, 4, 0x8C20);
                put_picture(text_locate(17, 10), 2, 5, 0x8C24);
            }
            bonus.count++;
            shown = bonus.energy_points * bonus.count;
            shown = (u32)shown >> 4;
            split_digits(shown, digits);
            draw_big_number(text_locate(22, 10), digits, 0x8C00);
            if (bonus.count > 15) {
                bonus_step[0]++;
                bonus.count = 0;
            }
            break;
        case 2:
            if (!bonus.count) {
                put_picture(text_locate(12, 14), 2, 4, 0x8C40);
                put_picture(text_locate(17, 14), 2, 5, 0x8C24);
            }
            bonus.count++;
            shown = bonus.time_points * bonus.count;
            split_digits(shown = (u32)shown >> 4, digits);
            draw_big_number(text_locate(22, 14), digits, 0x8C00);
            if (bonus.count > 15) {
                bonus_step[0]++;
                bonus.count = 0;
            }
            break;
        case 3:
            put_picture(text_locate(17, 18), 2, 5, 0x8C60);
            split_digits(bonus.total, digits);
            draw_big_number(text_locate(22, 18), digits, 0x8C00);
            score += bonus.total;
            if (0xF423F < (u32)score)
                score = 0xF423F;
            draw_score();
            if (bonus.energy < 0x1000) {
                shown = (u32)(bonus.total * 2048) / 20000;
                most = 1024;
                if (strength > 0x3FFF)
                    most >>= 1;
                player.energy_change += (most += shown);
            }
            bonus_step[0]++;
            bonus.unknown_2 = 0;
            break;
        case 4:
            if (bonus.unknown_2 == 16)
                if (bonus_on) {
                    put_picture(text_locate(13, 22), 2, 14, 0x8CE0);
                    sound_play(24);
                }
            if (bonus.unknown_2 > 96) {
                clear_bonus();
                bonus_step[0] = 0;
            }
            break;
        }
    bonus.unknown_2++;
    return bonus_step[0];
}

void read_stick(s16 *left_right, s16 *up_down)
{
    *left_right = (*up_down = 0);
    if (!player.form) {
        if (!(pad_now[0] & button_up_2))
            *up_down = 1;
        if (!(pad_now[0] & button_down_2[0]))
            *up_down = -1;
        if (!(pad_now[0] & button_robot_left))
            *left_right = -1;
        if (!(pad_now[0] & button_robot_right[0]))
            *left_right = 1;
    } else {
        if (!(pad_now[0] & button_up))
            *up_down = 1;
        if (!(pad_now[0] & button_down))
            *up_down = -1;
        if (!(pad_now[0] & button_plane_left))
            *left_right = -1;
        if (!(pad_now[0] & button_plane_right[0]))
            *left_right = 1;
    }
}
