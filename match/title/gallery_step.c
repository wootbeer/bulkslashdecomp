/* by itself: its declarations differ from the others' */
#include "menu.h"
extern s32 sound_play();
extern s32 read_menu_pad();
extern void load_gallery_picture();
extern u16 menu_pad_new;
extern s16 menu_choice[];
s32 gallery_step(void)
{
    read_menu_pad();
    if (menu_choice[3] != menu_choice[0]) {
        load_gallery_picture(menu_choice[0]);
        menu_choice[3] = menu_choice[0];
    }
    menu_choice[4] = 0;
    if (~menu_pad_new & 0x4008 && menu_choice[0] > 0) {
        menu_choice[0]--;
        menu_choice[4] = -1;
        sound_play(0);
    }
    if (~menu_pad_new & 0x8080 && menu_choice[0] < menu_choice[1] - 1) {
        menu_choice[0]++;
        menu_choice[4] = 1;
        sound_play(0);
    }
    if (!(menu_pad_new & 256)) {
        sound_play(22);
        return 0;
    }
    return 1;
}


