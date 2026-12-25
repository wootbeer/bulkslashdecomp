/* Last boss more */
#include "stage.h"

extern Shot shots[64];
extern u8 free_shot_count;
extern s32 new_shot();

void shoot_last_boss_snake(position, yaw, pitch)
    Vector *position;
    s16 yaw;
    s16 pitch;
{
    s16 shot, shot2, value, i;
    s32 shot3;

    if (free_shot_count > 3) {
        shot = -1;
        shot2 = -1;
        value = 0;
        for (i = 0; i <= 3; i++) {
            shot3 = shot;
            shot = new_shot(31, position, value, yaw, pitch);
            if (shot2 < 0)
                shot2 = shot;
            if (shot3 >= 0)
                shots[(s16)shot3].work[7] = shot;
            shots[shot].work[6] = shot3;
            value++;
        }
        shots[shot2].work[5] = shot;
        shots[shot].work[7] = -1;
    }
}
