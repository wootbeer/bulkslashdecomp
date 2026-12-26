/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 push_player_from_walls();
extern s32 push_player_from_floor();
extern Player player;
#define ABS(x) ((x) >= 0 ? (x) : -(x))
s32 move_player_inside(Vector *from, Vector *to)
{
    Vector step, push;
    s32 i, up, down, sideways, longest, steps, walls, walking;

    step.x = to->x - from->x;
    to->x = from->x;
    step.y = to->y - from->y;
    to->y = from->y;
    step.z = to->z - from->z;
    to->z = from->z;
    longest = ABS(step.x) > ABS(step.y) ? step.x : step.y;
    longest = ABS(longest) > ABS(step.z) ? longest : step.z;
    steps = ABS(longest);
    steps = steps / 0xA0000 + 1;
    step.x = step.x / steps;
    step.y = step.y / steps;
    step.z = step.z / steps;
    sideways = 0;
    if (ABS(step.x) >= ABS(step.z))
        sideways = 1;
    longest = step.y >= 0 ? -0xC0000 : 0xC0000;
    up = 0;
    down = 0;
    for (i = 0; i < steps; i++) {
        to->x += step.x;
        to->y += step.y;
        to->z += step.z;
        walking = 0;
        if (!player.form && !player.transforming)
            if (to->y > -0x120000)
                walking = 1;
        to->y += longest;
        walls = push_player_from_walls(to, &push, sideways, walking);
        if (walls) {
            if (walls > 0) {
                to->x += push.x;
                to->z += push.z;
            } else {
                to->x = from->x;
                to->y = from->y;
                to->z = from->z;
            }
        }
        to->y -= longest;
        if (push_player_from_floor(to, &push, -1)) {
            to->y += push.y;
            if (push.y > 0)
                up++;
        }
        if (push_player_from_floor(to, &push, 1)) {
            to->y += push.y;
            if (push.y < 0)
                down--;
        }
        if (walls < 0)
            break;
    }
    if (!down && up)
        down = up;
    return down;
}
