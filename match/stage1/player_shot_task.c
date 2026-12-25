/* by itself: its declarations differ from the others' */
#include "stage.h"
extern PlayerShot player_shots[48];
extern s16 blast_hits;
extern s16 chain_count;
extern s32 chain_points;
extern s8 data_0605C9B8[];
extern s16 data_0605C9D0;
extern s32 data_0605C9DC;
extern s8 data_0605EF44[];
extern s16 data_0605EFA4;
extern s8 free_player_effect_count[];
extern u8 free_player_shot_count[];
extern u8 free_player_shots[];
extern s32 player_shot_routines[];
extern s16 stage_result;
extern void choose_homing_targets();
extern s32 get_chain_points();
extern s32 make_player_shot_blasts();
extern void run_player_shot();
extern s32 say_line();
void player_shot_task(void){
    s8 i, count, last, n;
    s16 flags;

    count = i = 0;
    data_0605EF44[0] = count;
    for (; i < 40; i++)
        if (!player_shots[i].flags)
            free_player_shots[count++] = i;
    free_player_shot_count[0] = count;
    i = count = 40;
    data_0605C9B8[0] = count;
    for (; i < 48; i++)
        if (!player_shots[i].flags)
            free_player_shots[count++] = i;
    free_player_effect_count[0] = count - data_0605C9B8[0];
    make_player_shot_blasts();
    blast_hits = 0;
    for (count = 0; count < 48; count++) {
        if (player_shots[count].flags & 1 && player_shots[count].flags & 2) {
            run_player_shot(player_shot_routines[player_shots[count].kind], count);
            player_shots[count].age++;
        }
    }
    last = 48;
    for (count = 0; count < 40; count++) {
        if ((player_shots[count].flags & 0x8002) == 0x8002) {
            n = count;
            do {
                if (player_shots[n].hits & 0x8080) {
                    next_striking_shot[last] = n;
                    last = n;
                }
                n = player_shots[n].after;
            } while (n >= 0);
        }
    }
    next_striking_shot[last] = -1;
    choose_homing_targets();
    if (chain_count > 99)
        chain_count = 99;
    data_0605EFA4 = 0;
    if (!blast_hits) {
        data_0605EFA4 = chain_count;
        if (chain_count > 3 && data_0605C9D0 <= chain_count && !stage_result)
            say_line(6, chain_count);
        if (chain_count > 0) {
            chain_points = data_0605C9DC = get_chain_points(chain_count);
        }
        chain_count = data_0605C9D0 = 0;
    } else if (chain_count > 3 && !data_0605C9D0) {
        if (!stage_result)
            say_line(6, 0);
        data_0605C9D0 = 8;
    }
}

