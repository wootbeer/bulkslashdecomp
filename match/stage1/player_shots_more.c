/* Player shots more */
#include "stage.h"

extern PlayerShot player_shots[48];
extern void free_player_shot();

void cut_player_shot_parts(s8 number, s8 parts2)
{
    s8 shot, i;
    s32 shot2;

    shot = player_shots[number].root;
    if (player_shots[shot].after >= 0) {
        if (parts2 == 1)
            player_shots[shot].flags &= -5;
        for (i = 0; i < parts2; i++) {
            player_shots[shot].parts = parts2;
            shot2 = shot;
            shot = player_shots[shot].after;
        }
        player_shots[shot2].after = -1;
        free_player_shot(shot);
    }
}
