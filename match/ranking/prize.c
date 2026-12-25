/* Prize */
#include "menu.h"

extern s16 menu_frames, ranking_result;
extern u16 menu_pad_new;
extern s32 best_score;
extern Part parts[64];
extern NameEntry menu_state;
extern void free(), slScrMosSize(), slScrMosaicOn(), end_prize(), init_prize(), slSynch(), slTVOn();
extern s32 read_menu_pad(), menu_frame(), soft_reset_asked(), start_color_offset_fade(), sound_play(), slSin(), slMulFX(), slCos();

s32 prize_step(void)
{
    s32 result;

    if (*((s16 *)free) && !(menu_frames & 1)) {
        slScrMosSize(*((u16 *)free), *((u16 *)free));
        if (!(--(*((s16 *)free))))
            slScrMosaicOn(0);
    }
    read_menu_pad();
    if (~menu_pad_new & 3840)
        if (*((s16 *)free))
            result = 0;
        else
            result = 1;
    else
        result = 0;
    return result;
}

void show_prize(void)
{
    Vector value = {-256, -256, -256};
    Vector value2 = {0, 0, 0};
    Vector value3 = {-80, -80, -80};

    if ((u32)best_score > 0x1869F) {
        init_prize();
        start_color_offset_fade(0, 1, 16, &value, &value2);
        slSynch();
        slTVOn();
        slSynch();
        while (!ranking_result) {
            ranking_result = prize_step();
            menu_frame();
            if (soft_reset_asked())
                ranking_result = -1;
        }
        start_color_offset_fade(0, 1, 16, &value2, &value);
        end_prize();
    }
}

void part_name_entry_head(s16 number)
{
    s8 *text = "NAME ENTRY";
    s32 x, i, part;

    if (parts[number].flags > 0) {
        parts[number].flags |= -0x8000;
        x = -0xFC0000;
        part = number;
        for (i = 0; part >= 0; i++) {
            parts[part].draw_flags |= -32640;
            if (text[i] == ' ') {
                i++;
                x += 0x400000;
            }
            parts[part].model = text[i] - 49;
            parts[part].position.x = x;
            parts[part].position.y = -0xC00000;
            parts[part].position.z = 0x1800000;
            x += 0x380000;
            part = parts[part].after;
        }
    }
}

void part_letter_wheel(s16 number)
{
    s8 part;
    s32 i;
    s16 angle;

    if (parts[number].flags > 0) {
        parts[number].flags |= -0x8000;
        parts[number].position.x = 0;
        parts[number].position.y = 0;
        parts[number].position.z = 0x2000000;
        parts[number].turn_order = 4;
        parts[number].angle.y = -0x4000;
        parts[number].angle.x = -2560;
        parts[number].hidden = 0;
        part = parts[number].after;
        for (i = 0; i <= 39; i++) {
            parts[part].model = i + 16;
            parts[part].turn_order = 2;
            parts[part].angle.y = i * 1638 + 0x4000;
            angle = i * 1638;
            parts[part].position.x = slMulFX(0x1540000, slCos(angle));
            parts[part].position.y = 0;
            parts[part].position.z = slMulFX(0x1540000, slSin(angle));
            part = parts[part].after;
        }
        parts[number].work[2] = menu_state.letter;
    }
    if (parts[number].step) {
        if (parts[number].work[3] > 0)
            parts[number].angle.y = parts[number].work[1] + slMulFX(parts[number].work[0] << 14, -1638);
        else
            parts[number].angle.y = parts[number].work[1] - slMulFX(parts[number].work[0] << 14, -1638);
        if (++parts[number].work[0] > 4) {
            parts[number].step = 0;
            parts[number].angle.y = menu_state.letter * -1638 - 0x4000;
            menu_state.turning = 0;
        }
        for (part = parts[number].after; part >= 0; part = parts[part].after)
            parts[part].scale.x = (parts[part].scale.y = 0x10000);
        parts[number].work[7] = 0;
    } else {
        part = parts[number].after;
        if (menu_state.letter)
            for (i = 0; i < menu_state.letter; i++)
                part = parts[part].after;
        parts[part].scale.x = (parts[part].scale.y = slSin(parts[number].work[7] & 0x7FFF) + 0x10000);
        parts[number].work[7] += 512;
    }
    if (!parts[number].step) {
        if (parts[number].work[2] != menu_state.letter)
            parts[number].angle.y = menu_state.letter * -1638 - 0x4000;
        parts[number].work[2] = menu_state.letter;
        if (menu_state.move) {
            parts[number].work[1] = menu_state.letter * -1638 - 0x4000;
            menu_state.letter += menu_state.move;
            i = 0;
            if (menu_state.at != 3) {
                if (menu_state.letter < 0)
                    menu_state.letter = 39;
                if (menu_state.letter > 39)
                    menu_state.letter = 0;
            } else {
                if (menu_state.letter <= 37) {
                    menu_state.move = 0;
                    menu_state.letter = 39;
                    i = 1;
                }
                if (menu_state.letter > 39) {
                    menu_state.move = 0;
                    menu_state.letter = 38;
                    i = 1;
                }
            }
            if (!i) {
                parts[number].step = 1;
                parts[number].work[0] = 0;
                parts[number].work[3] = menu_state.move;
                menu_state.turning = 1;
                sound_play(0);
            }
        }
    }
}

void part_name(s16 number)
{
    u8 *name = menu_state.name;
    s32 i, x, part;

    if (parts[number].flags > 0) {
        parts[number].flags |= -0x8000;
        x = -0x400000;
        for (part = number; part >= 0; part = parts[part].after) {
            parts[part].draw_flags |= -32640;
            parts[part].hidden = -1;
            parts[part].model = 0;
            parts[part].position.x = x;
            parts[part].position.y = -0x100000;
            parts[part].position.z = 0x800000;
            x += 0x400000;
        }
        parts[number].work[0] = 0;
    } else if (parts[number].work[0] != menu_state.at) {
        part = number;
        if (menu_state.at) {
            for (i = 0; i < menu_state.at - 1; i++) {
                parts[part].hidden = 0;
                part = parts[part].after;
            }
            parts[part].hidden = 0;
            parts[part].model = name[menu_state.at - 1] - 49;
            part = parts[part].after;
        }
        for (; part >= 0; part = parts[part].after)
            parts[part].hidden = -1;
        parts[number].work[0] = menu_state.at;
    }
}
