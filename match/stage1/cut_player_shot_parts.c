/* by itself: its declarations differ from the others' */
#include "stage.h"

extern PlayerShot player_shots[48];
extern void free_player_shot();

void cut_player_shot_parts(s8 shot, s8 count)
{
    s8 part, i;
    s32 last;

    part = player_shots[shot].root;
    if (player_shots[part].after >= 0) {
        if (count == 1)
            player_shots[part].flags &= -5;
        for (i = 0; i < count; i++) {
            player_shots[part].parts = count;
            last = part;
            part = player_shots[part].after;
        }
        player_shots[last].after = -1;
        free_player_shot(part);
    }
}
