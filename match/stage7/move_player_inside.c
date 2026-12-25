/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 push_out_of_walls();
extern s32 push_out_of_floor_or_ceiling();
#define ABS(x) ((x) >= 0 ? (x) : -(x))
s32 move_player_inside(Vector *from, Vector *to)
{
    Vector step, push;
    s32 i, up, down, sideways, longest, steps, walls;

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
        to->y += longest;
        walls = push_out_of_walls(to, &push, sideways);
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
        if (push_out_of_floor_or_ceiling(to, &push, -1)) {
            to->y += push.y;
            if (push.y > 0)
                up++;
        }
        if (push_out_of_floor_or_ceiling(to, &push, 1)) {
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


