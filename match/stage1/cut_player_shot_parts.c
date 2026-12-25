/* by itself: its declarations differ from the others' */
#include "stage.h"

extern PlayerShot player_shots[48];
extern void free_player_shot();

void cut_player_shot_parts(s8 a0, s8 a1)
{
    s8 v9, v25;
    s32 v35;

    v9 = player_shots[a0].root;
    if (player_shots[v9].after >= 0) {
        if (a1 == 1)
            player_shots[v9].flags &= -5;
        for (v25 = 0; v25 < a1; v25++) {
            player_shots[v9].parts = a1;
            v35 = v9;
            v9 = player_shots[v9].after;
        }
        player_shots[v35].after = -1;
        free_player_shot(v9);
    }
}



