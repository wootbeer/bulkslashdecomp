/* Map more */
#include "stage.h"

extern s16 *height_map;
extern s32 check_off_map();
extern s16 get_ceiling_height_at();

s32 check_map(Vector *position)
{
    s32 y, column, bottom;
    s16 top, hit;

    if (check_off_map(position)) {
        top = 0;
        bottom = 0;
    } else {
        column = (u8)((u32)position->x >> 20);
        y = position->z;
        y = ((u32)y >> 12) & 0xFF00;
        column += y;
        top = height_map[column];
        bottom = (u32)(top & 0x7F00) >> 4;
        top = (top & 127) * 16 + bottom;
    }
    y = (s16)(-position->y >> 16);
    if ((s16)y < bottom)
        top = 0;
    y = (s16)y;
    hit = top > y;
    top = (y < get_ceiling_height_at(position)) ? (hit) : (1);
    return top;
}
