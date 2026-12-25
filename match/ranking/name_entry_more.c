/* Name entry more */
#include "menu.h"

typedef struct { s16 place, at, letter; u8 name[4]; s16 turning, move; } NameEntry;
extern s16 data_06014F88, menu_frames, menu_pad_new, ranking_result, ranking_time_left;
extern u8 data_06014F82[];
extern NameEntry data_06014F7C;
extern s32 best_score;
extern void free(), check_name();
extern s32 add_to_ranking(), read_menu_pad(), sound_play();

void name_entry_step(void)
{
    u8 *name = data_06014F7C.name;
    u16 pad;

    if (!(menu_frames & 1)) {
        pad = read_menu_pad();
        data_06014F7C.move = 0;
        if (!((pad >> 14) & 1))
            data_06014F7C.move = -1;
        if (!(pad >> 15))
            data_06014F7C.move = 1;
        if (1536 != (menu_pad_new & 1536) && !data_06014F7C.turning) {
            switch (data_06014F7C.letter) {
            case 38:
                if (data_06014F7C.at) {
                    data_06014F7C.at--;
                    data_06014F7C.letter = name[data_06014F7C.at] - 'A';
                    name[data_06014F7C.at] = 0;
                }
                break;
            case 39:
                name[data_06014F7C.at] = 0;
                check_name(name);
                add_to_ranking((u16)data_06014F7C.place, best_score, name);
                ranking_result = 1;
                break;
            default:
                name[data_06014F7C.at] = data_06014F7C.letter + 'A';
                data_06014F7C.at++;
                if (data_06014F7C.at == 3)
                    data_06014F7C.letter = 39;
                break;
            }
            sound_play(1);
        }
        if (!(--ranking_time_left)) {
            check_name(name);
            add_to_ranking((u16)data_06014F7C.place, best_score, name);
            ranking_result = 1;
        }
    }
}
