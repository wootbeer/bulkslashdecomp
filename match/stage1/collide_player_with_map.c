/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Player player;
extern s32 push_player_from_floor();
extern s32 push_player_from_walls();
#define ABS(x) ((x) >= 0 ? (x) : -(x))
s32 collide_player_with_map(Vector *from, Vector *place)
{
    Vector d, push;
    s32 far, steps, i, up, top, bottom, along_x, state, hit;

    d.x = place->x - from->x;
    place->x = from->x;
    d.y = place->y - from->y;
    place->y = from->y;
    d.z = place->z - from->z;
    place->z = from->z;
    up = ABS(d.x) > ABS(d.y) ? d.x : d.y;
    far = ABS(up) > ABS(d.z) ? up : d.z;
    steps = ABS(far) / 0xA0000 + 1;
    d.x /= steps;
    d.y /= steps;
    d.z /= steps;
    along_x = 0;
    if (ABS(d.x) >= ABS(d.z))
        along_x = 1;
    if (d.y >= 0)
        up = -0xC0000;
    else
        up = 0xC0000;
    top = 0;
    bottom = 0;
    for (i = 0; i < steps; i++) {
        place->x += d.x;
        place->y += d.y;
        place->z += d.z;
        state = 0;
        if (!player.form && !player.transforming)
            if (place->y > -0x120000)
                state = 1;
        place->y += up;
        hit = push_player_from_walls(place, &push, along_x, state);
        if (hit) {
            if (hit > 0) {
                place->x += push.x;
                place->z += push.z;
            } else {
                place->x = from->x;
                place->y = from->y;
                place->z = from->z;
            }
        }
        place->y -= up;
        if (push_player_from_floor(place, &push, -1)) {
            place->y += push.y;
            if (push.y > 0)
                top++;
        }
        if (push_player_from_floor(place, &push, 1)) {
            place->y += push.y;
            if (push.y < 0)
                bottom--;
        }
        if (hit < 0)
            break;
    }
    if (!bottom && top)
        bottom = top;
    return bottom;
}




