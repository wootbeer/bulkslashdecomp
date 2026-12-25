/* by itself: its declarations differ from the others' */
#include "stage.h"
extern GiantStart giant_starts[];
#define ABS(x) ((x) >= 0 ? (x) : -(x))
void giant_snap_to_start(s32 start, Vector *position)
{
    s32 x, z;

    x = (position->x >> 16) - giant_starts[start].x;
    x = ABS(x);
    if (x < 128) {
        z = (position->z >> 16) - giant_starts[start].z;
        z = ABS(z);
        if (z < 128) {
            position->x = giant_starts[start].x << 16;
            position->z = giant_starts[start].z << 16;
        }
    }
}


