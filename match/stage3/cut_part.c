/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct { s16 flags, unknown_02[2], hit_by, unknown_08[6]; FIXED position[3]; s16 unknown_20[31]; u8 parts, root; s8 before, after; u8 index, parent; s16 unknown_64[32]; FIXED place[3]; s16 work[32]; } ObjectAll;
extern ObjectAll objects[];
void cut_part(s32 object)
{
    s8 before;
    s32 i, index, j;

    j = objects[object].after;
    before = objects[object].before;
    objects[j].before = before;
    objects[before].after = j;
    i = objects[object].root;
    index = objects[object].index;
    do {
        if (objects[i].index >= index)
            objects[i].index--;
        if (objects[i].parent >= index)
            objects[i].parent--;
        objects[i].parts--;
        i = objects[i].after;
    } while (i >= 0);
    objects[object].flags = (objects[object].flags & 131) | 3;
    objects[object].hit_by &= 0x7F7F;
    objects[object].parent = -1;
    objects[object].index = 0;
    objects[object].root = object;
    objects[object].before = -1;
    objects[object].after = -1;
    objects[object].parts = 1;
    for (j = 0; j <= 2; j++)
        objects[object].position[j] = objects[object].place[j];
}



