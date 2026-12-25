/* Save failed */
#include "menu.h"

extern u16 menu_pad_new;
extern s16 ranking_result;
extern s32 read_menu_pad(), menu_frame(), soft_reset_asked();
extern void end_save_failed(), init_save_failed();

void save_failed_step(void)
{
    read_menu_pad();
    if (~menu_pad_new & 256)
        ranking_result = 1;
}

void save_failed(void)
{
    init_save_failed();
    while (!ranking_result) {
        save_failed_step();
        menu_frame();
        if (soft_reset_asked())
            ranking_result = -1;
    }
    end_save_failed();
}
