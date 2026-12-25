/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Object objects[112];
extern PlayerShot player_shots[48];
extern s16 bezier_points[];
void choose_bezier_targets(s32 a0){
    s16 found[8];
    s32 far[112];
    Vector place;
    s32 i, count, d, n, near, best, j, m;
    s16 *points = (s16 *)0x060B8000;

    place.x = player_shots[a0].position.x;
    place.y = player_shots[a0].position.y;
    place.z = player_shots[a0].position.z;
    count = 0;
    for (i = 0; i < 112; i++) {
        if (objects[i].flags & 1 && !(objects[i].hit & 0x100) && objects[i].hit_by < 0 && objects[a0].kind > 7 && objects[i].life > 0) {
            d = objects[i].matrix.place.x - place.x >> 16;
            n = d * d;
            d = objects[i].matrix.place.y - place.y >> 16;
            n += d * d;
            d = objects[i].matrix.place.z - place.z >> 16;
            n += d * d;
            if (n < 0x90000) {
                far[i] = n;
                points[count++] = i;
            }
        }
    }
    points[count] = -1;
    for (i = 0; i < 8; i++)
        found[i] = -1;
    m = 4;
    for (j = 0; j < 4; j++) {
        best = -1;
        near = 0x90000;
        count = 0;
        i = points[count++];
        while (i >= 0) {
            n = far[i];
            if (n < near) {
                near = n;
                best = i;
            }
            i = points[count++];
        }
        if (best < 0)
            break;
        found[m++] = best;
        far[best] = 0x800000;
    }
    i = a0;
    while (player_shots[i].after >= 0)
        i = player_shots[i].after;
    for (count = 0; count < 4; count++) {
        player_shots[i].work[0] = found[--m];
        i = player_shots[i].before;
    }
}

