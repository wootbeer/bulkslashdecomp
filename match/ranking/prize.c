/* Prize */
#include "menu.h"

extern s16 menu_frames, ranking_result;
extern u16 menu_pad_new;
extern s32 best_score;
extern void free(), slScrMosSize(), slScrMosaicOn(), end_prize(), init_prize(), slSynch(), slTVOn();
extern s32 read_menu_pad(), menu_frame(), soft_reset_asked(), start_color_offset_fade();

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
