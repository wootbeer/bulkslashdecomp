/* Briefing */
#include "menu.h"

extern s16 briefing_letter, briefing_letter_count, briefing_wait[], briefing_lines_wanted, briefing_column, briefing_scroll[];
extern s16 briefing_lines_left, briefing_row, menu_frames, select_result;
extern s32 VDP2_SCYIN0;
extern SelectMenu menu_state;
extern u16 menu_pad_new, menu_pad_now;
extern void free(), menu_frame(), init_briefing(), slSynch(), slTVOn();
extern s32 put_kanji_16(), slLocate(), load_animation(), read_menu_pad(), sound_play(), soft_reset_asked(), start_color_offset_fade();

void briefing_type(void)
{
    s16 *briefing_lines_left2;
    s16 *briefing_lines_left3;
    s32 text, briefing_row_now, briefing_letter_now, value, value2, briefing_column_now;

    text = slLocate(2, 6);
    if (!briefing_wait[0] && !(--(*((s16 *)free)))) {
        briefing_column_now = text + briefing_column * 4;
        briefing_row_now = briefing_column_now + briefing_row * 256;
        briefing_letter_now = briefing_letter;
        briefing_letter = briefing_letter_now + 1;
        put_kanji_16((s16)briefing_letter_now, briefing_row_now);
        if (++briefing_column == 10) {
            briefing_column = 0;
            briefing_row++;
            briefing_lines_left2 = &briefing_lines_left;
            if (!(--(&briefing_lines_left)[0])) {
                briefing_wait[0] = 1;
                value = 3;
                *briefing_lines_left2 = value;
            } else if (briefing_row > 2) {
                value = 4;
                briefing_lines_left2 = briefing_scroll;
                *briefing_lines_left2 = value;
            }
        }
        *((s16 *)free) = 4;
    }
    if (briefing_letter >= briefing_letter_count) {
        if (briefing_lines_wanted) {
            briefing_letter_count += briefing_lines_wanted;
            briefing_lines_wanted = 0;
            briefing_column = 0;
            briefing_row++;
            briefing_wait[0] = 1;
            briefing_lines_left3 = &briefing_lines_left;
            value2 = 3;
        } else {
            briefing_lines_left3 = briefing_wait;
            value2 = -1;
        }
        *briefing_lines_left3 = value2;
    }
    if (briefing_scroll[0]) {
        VDP2_SCYIN0 += 0x40000;
        briefing_scroll[0]--;
    }
}

void briefing_step(void)
{
    Vector unused;

    briefing_type();
    read_menu_pad();
    if (~menu_pad_now & 3584 && !briefing_wait[0])
        menu_state.step = 1;
    if (~menu_pad_new & 3584 && briefing_wait[0] > 0) {
        briefing_wait[0] = 0;
        if (briefing_row > 2)
            briefing_scroll[0] = 4;
    }
    menu_state.silent = 0;
    if (!(menu_pad_now & 0x4000))
        menu_state.silent = -1;
    if (!(menu_pad_now & 0x8000))
        menu_state.silent = 1;
    menu_state.time = 0;
    if (!(menu_pad_now & 0x1000))
        menu_state.time = -1;
    if (!(menu_pad_now & 0x2000))
        menu_state.time = 1;
    menu_state.frame = 0;
    if (!(menu_pad_now & 8))
        menu_state.frame = -1;
    if (!(menu_pad_now & 128))
        menu_state.frame = 1;
    if (~menu_pad_new & 3584 && briefing_wait[0] < 0) {
        sound_play(1);
        select_result = 1;
    }
    if (!menu_state.briefing_wait) {
        if (!(menu_pad_new & 256))
            select_result = -1;
    } else
        menu_state.briefing_wait--;
    if (!briefing_wait[0]) {
        if (!(menu_frames & 3)) {
            load_animation(0, menu_state.briefing_frame++);
            if (menu_state.briefing_frame == 12)
                menu_state.briefing_frame = 1;
        }
    } else if (menu_state.briefing_frame != 9 && menu_state.briefing_frame != 1 && !(menu_frames & 3)) {
        load_animation(0, menu_state.briefing_frame++);
        if (menu_state.briefing_frame == 12)
            menu_state.briefing_frame = 1;
    }
}

void end_briefing(void)
{
    s32 i;

    i = 0;
    do {
        i++;
        menu_frame();
    } while (i <= 31);
}

void briefing(void)
{
    Vector value = {-256, -256, -256};
    Vector value2 = {0, 0, 0};
    Vector value3 = {-80, -80, -80};

    init_briefing();
    start_color_offset_fade(0, 67, 16, &value, &value2);
    slSynch();
    slTVOn();
    slSynch();
    while (!select_result) {
        menu_frame();
        briefing_step();
        if (soft_reset_asked())
            select_result = -1;
    }
    start_color_offset_fade(0, 67, 16, &value2, &value);
    end_briefing();
}
