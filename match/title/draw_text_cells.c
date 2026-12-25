#include "menu.h"

void draw_text_cells(u16 character, s16 *to, s16 count)
{
    s32 i;

    character = character * 4 + 0x800;
    for (i = 0; i < count; i++) {
        *to = character;
        to[1] = character + 1;
        to[64] = character + 2;
        to[65] = character + 3;
        character += 4;
        to += 2;
    }
}
