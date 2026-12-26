/* by itself: its declarations differ from the others' */
#include "menu.h"
extern Part parts[];
void free_part(s8 part)
{
    while (part >= 0) {
        parts[part].flags = 0;
        part = parts[part].after;
    }
}
