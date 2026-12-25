/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Object objects[112];
extern s32 new_object_parts();
s32 add_object_parts(s8 a0, u8 a1){
    s8 first, last, i, index;

    first = new_object_parts(objects[a0].kind, &objects[a0].position, objects[a0].argument, -1, a1);
    if (first < 0)
        return -1;
    last = objects[a0].root;
    while (i >= 0) {
        last = i;
        objects[i].parts += a1;
        i = objects[i].after;
    }
    objects[last].after = first;
    objects[first].before = last;
    objects[first].flags &= ~2;
    objects[first].flags |= 4;
    index = objects[last].index + 1;
    for (i = first; i >= 0; i = objects[i].after) {
        objects[i].root = objects[last].root;
        objects[i].index = index++;
        objects[i].parts = objects[last].parts;
    }
    return first;
}

