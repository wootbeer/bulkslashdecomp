/* Prize */
#include "menu.h"

extern s16 navigator, saved_words[21], ranking_result, menu_frames;
extern RankingMenu menu_state;
extern s32 best_score, VDP2_SCXIN0, VDP2_SCYIN0;
extern u16 menu_pad_new;
extern Part parts[64];
extern s32 clear_screens(), close_stage(), color_fade_task(), load_overlay(), send_palettes(), slDynamicFrame(), slScrAutoDisp();
extern s32 start_color_fade(), read_menu_pad(), menu_frame(), soft_reset_asked(), start_color_offset_fade(), sound_play(), slSin(), slMulFX();
extern s32 slCos();
extern void read_section_again(), slBack1ColSet(), slCharNbg0(), slMapNbg0(), slPageNbg0(), slPlaneNbg0(), slScrMosSize(), slScrMosaicOn();
extern void slScrTransparent(), slSetScrTVMode(), slSynch(), slTVOff(), slVRAMMode(), slTVOn();

void init_prize(void)
{
    s32 picture;

    slTVOff();
    slSynch();
    clear_screens();
    slSetScrTVMode(24);
    slDynamicFrame(1);
    slVRAMMode(1);
    slCharNbg0(16, 0);
    slPageNbg0(0x25E40000, 0, 0);
    slPlaneNbg0(1);
    slMapNbg0(0x25E38000, 0x25E38000, 0x25E38000, 0x25E38000);
    slScrTransparent(0);
    slScrMosaicOn(1);
    slScrMosSize(16, 16);
    slBack1ColSet(0x25E7FFFE, 0x8000);
    picture = (u32)best_score / 100000 - 1;
    if (picture > 2)
        picture = 2;
    if (navigator >= 0) {
        slScrAutoDisp(0x10000);
        slSynch();
        load_overlay("BVD.BIN", -1);
        read_section_again((navigator * 3 + picture) * 3);
        read_section_again((navigator * 3 + picture) * 3 + 1);
        read_section_again((navigator * 3 + picture) * 3 + 2);
        close_stage();
        saved_words[navigator * 3 + picture] = 1;
    } else {
        slScrAutoDisp(0x10000);
        slSynch();
        load_overlay("BVD.BIN", -1);
        read_section_again(63);
        read_section_again(64);
        read_section_again(65);
        close_stage();
        saved_words[21] = 1;
    }
    start_color_fade(1, 3072, 0x1200, 256, 0, 0);
    color_fade_task();
    send_palettes();
    VDP2_SCXIN0 = (VDP2_SCYIN0 = 0);
    menu_state.choice = 16;
    ranking_result = 0;
    slScrAutoDisp(1);
}

s32 prize_step(void)
{
    s32 result;

    if (menu_state.choice && !(menu_frames & 1)) {
        slScrMosSize((u16)menu_state.choice, (u16)menu_state.choice);
        if (!(--menu_state.choice))
            slScrMosaicOn(0);
    }
    read_menu_pad();
    if (~menu_pad_new & 3840)
        if (menu_state.choice)
            result = 0;
        else
            result = 1;
    else
        result = 0;
    return result;
}

void end_prize(void)
{
    s32 i;

    for (i = 0; i < 32; i++)
        menu_frame();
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
        parts[number].work[2] = (*((NameEntry *)(&menu_state))).letter;
    }
    if (parts[number].step) {
        if (parts[number].work[3] > 0)
            parts[number].angle.y = parts[number].work[1] + slMulFX(parts[number].work[0] << 14, -1638);
        else
            parts[number].angle.y = parts[number].work[1] - slMulFX(parts[number].work[0] << 14, -1638);
        if (++parts[number].work[0] > 4) {
            parts[number].step = 0;
            parts[number].angle.y = (*((NameEntry *)(&menu_state))).letter * -1638 - 0x4000;
            (*((NameEntry *)(&menu_state))).turning = 0;
        }
        for (part = parts[number].after; part >= 0; part = parts[part].after)
            parts[part].scale.x = (parts[part].scale.y = 0x10000);
        parts[number].work[7] = 0;
    } else {
        part = parts[number].after;
        if ((*((NameEntry *)(&menu_state))).letter)
            for (i = 0; i < (*((NameEntry *)(&menu_state))).letter; i++)
                part = parts[part].after;
        parts[part].scale.x = (parts[part].scale.y = slSin(parts[number].work[7] & 0x7FFF) + 0x10000);
        parts[number].work[7] += 512;
    }
    if (!parts[number].step) {
        if (parts[number].work[2] != (*((NameEntry *)(&menu_state))).letter)
            parts[number].angle.y = (*((NameEntry *)(&menu_state))).letter * -1638 - 0x4000;
        parts[number].work[2] = (*((NameEntry *)(&menu_state))).letter;
        if ((*((NameEntry *)(&menu_state))).move) {
            parts[number].work[1] = (*((NameEntry *)(&menu_state))).letter * -1638 - 0x4000;
            (*((NameEntry *)(&menu_state))).letter += (*((NameEntry *)(&menu_state))).move;
            i = 0;
            if ((*((NameEntry *)(&menu_state))).at != 3) {
                if ((*((NameEntry *)(&menu_state))).letter < 0)
                    (*((NameEntry *)(&menu_state))).letter = 39;
                if ((*((NameEntry *)(&menu_state))).letter > 39)
                    (*((NameEntry *)(&menu_state))).letter = 0;
            } else {
                if ((*((NameEntry *)(&menu_state))).letter <= 37) {
                    (*((NameEntry *)(&menu_state))).move = 0;
                    (*((NameEntry *)(&menu_state))).letter = 39;
                    i = 1;
                }
                if ((*((NameEntry *)(&menu_state))).letter > 39) {
                    (*((NameEntry *)(&menu_state))).move = 0;
                    (*((NameEntry *)(&menu_state))).letter = 38;
                    i = 1;
                }
            }
            if (!i) {
                parts[number].step = 1;
                parts[number].work[0] = 0;
                parts[number].work[3] = (*((NameEntry *)(&menu_state))).move;
                (*((NameEntry *)(&menu_state))).turning = 1;
                sound_play(0);
            }
        }
    }
}

void part_name(s16 number)
{
    u8 *name = (*((NameEntry *) (&menu_state))).name;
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
    } else if (parts[number].work[0] != (*((NameEntry *)(&menu_state))).at) {
        part = number;
        if ((*((NameEntry *)(&menu_state))).at) {
            for (i = 0; i < (*((NameEntry *)(&menu_state))).at - 1; i++) {
                parts[part].hidden = 0;
                part = parts[part].after;
            }
            parts[part].hidden = 0;
            parts[part].model = name[(*((NameEntry *)(&menu_state))).at - 1] - 49;
            part = parts[part].after;
        }
        for (; part >= 0; part = parts[part].after)
            parts[part].hidden = -1;
        parts[number].work[0] = (*((NameEntry *)(&menu_state))).at;
    }
}
