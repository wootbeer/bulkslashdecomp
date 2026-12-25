/* by itself: its declarations differ from the others' */
#include "menu.h"
extern NameEntry menu_state;
extern s32 best_score;
extern s16 menu_frames;
extern s16 menu_pad_new;
extern s16 ranking_result;
extern s16 ranking_time_left;
extern s32 add_to_ranking();
extern void check_name();
extern s32 read_menu_pad();
extern s32 sound_play();

void name_entry_step(void)
{
    u8 *name = menu_state.name;
    u16 pad;

    if (!(menu_frames & 1)) {
        pad = read_menu_pad();
        menu_state.move = 0;
        if (!((pad >> 14) & 1))
            menu_state.move = -1;
        if (!(pad >> 15))
            menu_state.move = 1;
        if (1536 != (menu_pad_new & 1536) && !menu_state.turning) {
            switch (menu_state.letter) {
            case 38:
                if (menu_state.at) {
                    menu_state.at--;
                    menu_state.letter = name[menu_state.at] - 'A';
                    name[menu_state.at] = 0;
                }
                break;
            case 39:
                name[menu_state.at] = 0;
                check_name(name);
                add_to_ranking((u16)menu_state.place, best_score, name);
                ranking_result = 1;
                break;
            default:
                name[menu_state.at] = menu_state.letter + 'A';
                menu_state.at++;
                if (menu_state.at == 3)
                    menu_state.letter = 39;
                break;
            }
            sound_play(1);
        }
        if (!--ranking_time_left) {
            check_name(name);
            add_to_ranking((u16)menu_state.place, best_score, name);
            ranking_result = 1;
        }
    }
}



