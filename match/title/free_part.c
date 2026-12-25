/* by itself: its declarations differ from the others' */
#include "menu.h"
extern Part parts[];
void free_part(s8 a0)
{
    while (a0 >= 0) {
        parts[a0].flags = 0;
        a0 = parts[a0].after;
    }
}


