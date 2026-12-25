/* by itself: its declarations differ from the others' */
#include "stage.h"
extern PlayerShot player_shots[48];
extern u8 free_player_shots[];
extern u8 player_shot_parts[];
extern void clear_player_shot();
s32 new_player_shot_from(u8 a0, Vector *a1, u16 a2, u8 a3, u8 a4, u8 *a5, u8 *a6){
    u8 at, first, before, i, n;
    s32 flags;

    if (!a4)
        a4 = player_shot_parts[a0];
    if (a4 > *a6)
        return -1;
    flags = a4 > 1 ? 7 : 3;
    before = 255;
    i = 0;
    *a6 -= a4;
    at = *a5;
    if (!a3)
        *a5 += a4;
    else
        at += *a6;
    first = free_player_shots[at];
    while (i < a4) {
        n = free_player_shots[at++];
        player_shots[n].flags = flags;
        player_shots[n].kind = a0;
        player_shots[n].position.x = a1->x;
        player_shots[n].position.y = a1->y;
        player_shots[n].position.z = a1->z;
        player_shots[n].parts = a4;
        player_shots[n].root = first;
        player_shots[n].before = before;
        player_shots[n].after = free_player_shots[at];
        player_shots[n].index = i++;
        player_shots[n].argument = a2;
        flags &= 0xFFFD;
        before = n;
    }
    player_shots[n].after = -1;
    clear_player_shot((s8)first);
    return first;
}

