#include "game.h"

extern int random_seed;

/* The C library's formula, for a number from 0 to 65535 */
int random(void)
{
    int x = random_seed * 1103515245 + 12345;
    int r;

    random_seed = x;
    r = (u32)x >> 16;
    if ((s16)x < 0)
        r++;
    return r;
}
