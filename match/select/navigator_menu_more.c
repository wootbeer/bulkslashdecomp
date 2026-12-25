/* Navigator menu more */
#include "menu.h"

extern SelectMenu menu_state;
extern s16 menu_frames, menu_pad_new, navigator, select_result;
extern u16 stages_cleared;
extern void load_animation();
extern s32 next_cleared_navigator(), read_menu_pad(), sound_play(), start_color_fade(), voice_play();

void navigator_menu_step(void)
{
    s16 times1[4] = {10, 16, 22, 0};
    s16 times2[4] = {6, 4, 14, 0};
    s16 times3[2] = {35, 0};
    s16 times4[2] = {24, 0};
    s16 times5[2] = {24, 0};
    s16 times6[2] = {19, 0};
    s16 times7[6] = {6, 4, 12, 8, 0};
    s16 *times[7] = {times1, times2, times3, times4, times5, times6, times7};
    u16 pad;
    s32 up, down;

    if (!(menu_frames & 3))
        if (!menu_state.step) {
            pad = read_menu_pad();
            up = pad & 0x1000;
            if (!up) {
                menu_state.choice = next_cleared_navigator(menu_state.choice, -1);
                if (menu_state.choice <= 6) {
                    load_animation(menu_state.choice, 0);
                    start_color_fade(1, menu_state.choice * 64 + 1024, 0x1400, 64, up, up);
                }
                sound_play(0);
            }
            down = pad & 0x2000;
            if (!down) {
                menu_state.choice = next_cleared_navigator(menu_state.choice, 1);
                if (menu_state.choice <= 6) {
                    load_animation(menu_state.choice, 0);
                    start_color_fade(1, menu_state.choice * 64 + 1024, 0x1400, 64, down, down);
                }
                sound_play(0);
            }
            if (3584 != (menu_pad_new & 3584)) {
                if (menu_state.choice <= 6) {
                    menu_state.step = 1;
                    menu_state.part = 0;
                    menu_state.silent = 0;
                    menu_state.time = times[menu_state.choice][0];
                    menu_state.frame = 0;
                    navigator = menu_state.choice;
                    voice_play(navigator * 8, 0);
                } else {
                    navigator = -1;
                    select_result = 1;
                }
                sound_play(1);
            }
            if (!(menu_pad_new & 256) && !stages_cleared)
                select_result = -1;
        } else
            switch (menu_state.step) {
            case 1:
                if (!menu_state.silent) {
                    load_animation(menu_state.choice, menu_state.frame++);
                    if (menu_state.frame == 12)
                        if (menu_state.time > 3)
                            menu_state.frame = 1;
                        else
                            menu_state.frame = 9;
                } else if (menu_state.frame != 1 && menu_state.frame != 9) {
                    load_animation(menu_state.choice, menu_state.frame++);
                    if (menu_state.frame == 12)
                        menu_state.frame = 1;
                }
                if (menu_state.step > 0 && !(--menu_state.time)) {
                    menu_state.part++;
                    menu_state.silent ^= 1;
                    menu_state.time = times[menu_state.choice][menu_state.part];
                    if (!menu_state.time)
                        menu_state.step++;
                }
                break;
            case 2:
                if (menu_state.silent)
                    if (menu_state.frame == 12)
                        select_result = 1;
                    else
                        load_animation(menu_state.choice, menu_state.frame++);
                else
                    select_result = 1;
                break;
            }
}
