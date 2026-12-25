/* Pad menu */
#include "menu.h"

extern s32 cd_music_fade_out(), cd_music_stop(), menu_frame(), pad_menu_step(), start_color_offset_fade();
extern void cd_music_task(), slSetScrTVMode(), slSynch(), init_pad_menu(), slTVOn();

void end_pad_menu(void)
{
    s32 value;

    cd_music_fade_out(32);
    value = 0;
    do {
        value++;
        cd_music_task();
        menu_frame();
    } while (value <= 31);
    cd_music_stop();
    slSetScrTVMode(0);
    slSynch();
}

void pad_menu(void)
{
    Vector value = {-256, -256, -256};
    Vector value2 = {0, 0, 0};
    Vector value3 = {-80, -80, -80};

    init_pad_menu();
    start_color_offset_fade(0, 67, 16, &value, &value2);
    slSynch();
    slTVOn();
    slSynch();
    do {
        menu_frame();
    } while (!pad_menu_step());
    start_color_offset_fade(0, 67, 16, &value2, &value);
    end_pad_menu();
}
