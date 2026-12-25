/* by itself: its declarations differ from the others' */
#include "stage.h"
extern PlayerShot player_shots[48];
extern u8 free_player_shot_count[];
extern u8 free_player_shots[];
extern u8 player_shot_parts[];
extern u16 target;
s32 new_player_shot_old(u8 a0, Vector *a1, u16 a2, u8 a3){
    s32 root;
    s32 flags, before;
    u8 i, at, shot;

    if (player_shot_parts[a0] > free_player_shot_count[0])
        return -1;
    flags = player_shot_parts[a0] > 1 ? 7 : 3;
    before = 255;
    i = 0;
    if (!a3)
        at = 0;
    else
        at = free_player_shot_count[0] - player_shot_parts[a0];
    root = free_player_shots[at];
    while (i < player_shot_parts[a0]) {
            shot = free_player_shots[at++];
            player_shots[shot].flags = flags;
            player_shots[shot].hit = 0;
            player_shots[shot].matrix_flags = 0;
            player_shots[shot].hits = 0;
            player_shots[shot].kind = a0;
            player_shots[shot].radius = 0;
            player_shots[shot].position.x = a1->x;
            player_shots[shot].position.y = a1->y;
            player_shots[shot].position.z = a1->z;
            player_shots[shot].speed.x = 0;
            player_shots[shot].speed.y = 0;
            player_shots[shot].speed.z = 0;
            player_shots[shot].offset.x = 0;
            player_shots[shot].offset.y = 0;
            player_shots[shot].offset.z = 0;
            player_shots[shot].angle.x = player_shots[shot].angle.y = player_shots[shot].angle.z = 0;
            player_shots[shot].scale.z = 0x10000;
            player_shots[shot].scale.y = 0x10000;
            player_shots[shot].scale.x = 0x10000;
            player_shots[shot].sprite_scale = 0x8280;
            player_shots[shot].turn_order = 0;
            player_shots[shot].parts = player_shot_parts[a0];
            player_shots[shot].root = root;
            player_shots[shot].before = before;
            player_shots[shot].after = free_player_shots[at];
            player_shots[shot].index = i++;
            player_shots[shot].parent = 0;
            player_shots[shot].model = 0;
            player_shots[shot].frame = 0;
            player_shots[shot].sprite_flags = 0;
            player_shots[shot].color = 0;
            player_shots[shot].sprite_angle = 0;
            player_shots[shot].step = 0;
            player_shots[shot].damage = 0;
            player_shots[shot].argument = a2;
            player_shots[shot].age = 0;
            player_shots[shot].swing_frames = 0;
            player_shots[shot].hidden = 0;
            player_shots[shot].work[0] = player_shots[shot].work[1] = player_shots[shot].work[2] = player_shots[shot].work[3] = 0;
            player_shots[shot].work[4] = player_shots[shot].work[5] = player_shots[shot].target = player_shots[shot].more_work[0] = 0;
            player_shots[shot].more_work[1] = player_shots[shot].more_work[2] = player_shots[shot].more_work[3] = player_shots[shot].more_work[4] = 0;
            player_shots[shot].more_work[5] = player_shots[shot].more_work[6] = 0;
            flags &= 0xFFFD;
            before = shot;
    }
    player_shots[shot].after = -1;
    free_player_shot_count[0] -= player_shot_parts[a0];
    if (!a3 && free_player_shot_count[0])
        for (shot = 0; shot < free_player_shot_count[0]; shot++)
            free_player_shots[shot] = free_player_shots[at++];
    return root;
}

