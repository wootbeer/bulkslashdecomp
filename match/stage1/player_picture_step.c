/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct { s8 *models; s32 unknown_4; } PlayerAnimation;

extern PlayerAnimation player_animation_models[];
extern Player player;

void player_picture_step(void)
{
    player.model = player_animation_models[player.animation].models[player.frame];
    if (player.held_frames) {
        player.model = player.held_picture;
        player.held_frames--;
    }
}
