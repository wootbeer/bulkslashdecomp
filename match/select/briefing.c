/* Briefing */
#include "menu.h"

typedef struct { s16 step, move, choice, part, silent, time, frame, wait, typing, type_frames, type_at, type_column, type_row, type_color, briefing_frame, briefing_wait; } SelectMenu;
extern s16 briefing_letter, briefing_letter_count, briefing_wait[], data_06014F96[], data_0603C568, data_0603C580[], data_0603C584, data_0603C588;
extern s16 data_06014F9A, data_06014F98, data_06014F88, data_06014F86, data_06014F84, menu_frames, select_result;
extern s32 data_060FFD34;
extern SelectMenu data_06014F7C;
extern u16 menu_pad_new, menu_pad_now;
extern void free(), menu_frame(), init_briefing(), slSynch(), slTVOn();
extern s32 put_kanji_16(), slLocate(), load_animation(), read_menu_pad(), sound_play(), soft_reset_asked(), start_color_offset_fade();

void briefing_type(void)
{
    s16 *p;
    s16 *p2;
    s32 text, value, briefing_letter_now, value2, value3, value4;

    text = slLocate(2, 6);
    if (!briefing_wait[0] && !(--(*((s16 *)free)))) {
        value4 = text + data_0603C568 * 4;
        value = value4 + data_0603C588 * 256;
        briefing_letter_now = briefing_letter;
        briefing_letter = briefing_letter_now + 1;
        put_kanji_16((s16)briefing_letter_now, value);
        if (++data_0603C568 == 10) {
            data_0603C568 = 0;
            data_0603C588++;
            p = &data_0603C584;
            if (!(--(&data_0603C584)[0])) {
                briefing_wait[0] = 1;
                value2 = 3;
                *p = value2;
            } else if (data_0603C588 > 2) {
                value2 = 4;
                p = data_0603C580;
                *p = value2;
            }
        }
        *((s16 *)free) = 4;
    }
    if (briefing_letter >= briefing_letter_count) {
        if (data_06014F96[0]) {
            briefing_letter_count += data_06014F96[0];
            data_06014F96[0] = 0;
            data_0603C568 = 0;
            data_0603C588++;
            briefing_wait[0] = 1;
            p2 = &data_0603C584;
            value3 = 3;
        } else {
            p2 = briefing_wait;
            value3 = -1;
        }
        *p2 = value3;
    }
    if (data_0603C580[0]) {
        data_060FFD34 += 0x40000;
        data_0603C580[0]--;
    }
}

void briefing_step(void)
{
    Vector unused;

    briefing_type();
    read_menu_pad();
    if (~menu_pad_now & 3584 && !briefing_wait[0])
        data_06014F7C.step = 1;
    if (~menu_pad_new & 3584 && briefing_wait[0] > 0) {
        briefing_wait[0] = 0;
        if (data_0603C588 > 2)
            data_0603C580[0] = 4;
    }
    data_06014F7C.silent = 0;
    if (!(menu_pad_now & 0x4000))
        data_06014F7C.silent = -1;
    if (!(menu_pad_now & 0x8000))
        data_06014F7C.silent = 1;
    data_06014F7C.time = 0;
    if (!(menu_pad_now & 0x1000))
        data_06014F7C.time = -1;
    if (!(menu_pad_now & 0x2000))
        data_06014F7C.time = 1;
    data_06014F7C.frame = 0;
    if (!(menu_pad_now & 8))
        data_06014F7C.frame = -1;
    if (!(menu_pad_now & 128))
        data_06014F7C.frame = 1;
    if (~menu_pad_new & 3584 && briefing_wait[0] < 0) {
        sound_play(1);
        select_result = 1;
    }
    if (!data_06014F7C.briefing_wait) {
        if (!(menu_pad_new & 256))
            select_result = -1;
    } else
        data_06014F7C.briefing_wait--;
    if (!briefing_wait[0]) {
        if (!(menu_frames & 3)) {
            load_animation(0, data_06014F7C.briefing_frame++);
            if (data_06014F7C.briefing_frame == 12)
                data_06014F7C.briefing_frame = 1;
        }
    } else if (data_06014F7C.briefing_frame != 9 && data_06014F7C.briefing_frame != 1 && !(menu_frames & 3)) {
        load_animation(0, data_06014F7C.briefing_frame++);
        if (data_06014F7C.briefing_frame == 12)
            data_06014F7C.briefing_frame = 1;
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
