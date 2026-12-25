/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Object objects[112];
extern Player player;
extern PlayerShot player_shots[48];
extern u16 target;
extern u32 slSquart();
void choose_homing_targets(void){
    u8 followed[113];
    u8 waiting[48];
    Point way;
    s16 count, i, best, j, n;
    s32 near, far;

    count = 0;
    for (i = 0; i < 112; i++)
        followed[i] = 0;
    for (i = 0; i < 40; i++) {
        if (player_shots[i].kind == 6 && (player_shots[i].flags & 0x8002) == 0x8002) {
            n = player_shots[i].target;
            if (n >= 0)
                followed[n]++;
            else
                {
                waiting[count] = i;
                count++;
            }
        }
    }
    if (count) {
        best = -1;
        near = 1024;
        for (i = 0; i < 112; i++) {
            if (objects[i].flags & 1 && !(objects[i].hit & 0x100) && objects[i].hit_by & 0x8000 && objects[i].kind > 7 && objects[i].life > 0) {
                way.x = (u32)(objects[i].matrix.place.x - player.position.x) >> 16;
                way.y = (u32)(objects[i].matrix.place.y - player.position.y) >> 16;
                way.z = (u32)(objects[i].matrix.place.z - player.position.z) >> 16;
                far = way.x * way.x + way.y * way.y;
                far += way.z * way.z;
                far = slSquart(far);
                if (followed[i])
                    far += (followed[i] + 1) * 256;
            } else
                far = 0x20000000;
            if (far < near) {
                best = i;
                near = far;
            }
        }
        if (best >= 0)
            for (j = 0; j < count; j++) {
                i = waiting[j];
                player_shots[i].target = best, j, n;
            }
    }
}

