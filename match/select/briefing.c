/* Briefing */
#include "menu.h"

extern s16 briefing_letter, briefing_letter_count, briefing_wait[], data_06014F96, data_0603C568, data_0603C580[], data_0603C584[], data_0603C588;
extern s16 select_result;
extern s32 data_060FFD34;
extern void free(), menu_frame(), briefing_step(), init_briefing(), slSynch(), slTVOn();
extern s32 put_kanji_16(), slLocate(), soft_reset_asked(), start_color_offset_fade();

void briefing_type(void)
{
    s16 *p;
    s16 *briefing_wait_now;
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
            p = data_0603C584;
            if (!(--data_0603C584[0])) {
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
        if (data_06014F96) {
            briefing_letter_count += data_06014F96;
            data_06014F96 = 0;
            data_0603C568 = 0;
            data_0603C588++;
            briefing_wait[0] = 1;
            briefing_wait_now = data_0603C584;
            value3 = 3;
        } else {
            briefing_wait_now = briefing_wait;
            value3 = -1;
        }
        *briefing_wait_now = value3;
    }
    if (data_0603C580[0]) {
        data_060FFD34 += 0x40000;
        data_0603C580[0]--;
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
