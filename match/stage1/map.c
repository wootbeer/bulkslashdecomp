/* Map */
#include "stage.h"

extern s32 data_0605C868, data_0605EF68;
extern u16 data_0605C860, data_0605C9E8, data_0605DE64, data_0605EF6C;
extern s16 data_0605C86C, data_0605C97C, data_0605C9BA, data_0605C9BE, data_0605CAF2, data_0605F0F2;
extern void load_map_square();
extern s32 slAtan(), slSquart();

s32 check_off_map(Vector *position)
{
    s32 result;

    if ((u32)(position->x - data_0605EF68 + 0x6000000) > 0xBFFFFFF)
        result = 1;
    else
        result = 0;
    if ((u32)(position->z - data_0605C868 + 0x6000000) > 0xBFFFFFF)
        result = 1;
    if ((u32)(position->x - 0x10100000) > 0x1FDFFFFF)
        result = 1;
    if ((u32)(position->z - 0x10100000) > 0x1FDFFFFF)
        return 1;
    return result;
}

void follow_map_task(void)
{
    if (data_0605CAF2) {
        load_map_square(data_0605C9E8, data_0605DE64, data_0605C9BA, data_0605C97C);
        if (data_0605CAF2 > 0) {
            data_0605DE64 = (data_0605DE64 + 1) & 31;
            data_0605C97C = (data_0605C97C + 1) & 7;
            data_0605CAF2--;
        } else {
            data_0605DE64 = (data_0605DE64 - 1) & 31;
            data_0605C97C = (data_0605C97C - 1) & 7;
            data_0605CAF2++;
        }
    }
    if (data_0605F0F2) {
        load_map_square(data_0605C860, data_0605EF6C, data_0605C86C, data_0605C9BE);
        if (data_0605F0F2 > 0) {
            data_0605C860 = (data_0605C860 + 1) & 31;
            data_0605C86C = (data_0605C86C + 1) & 7;
            data_0605F0F2--;
        } else {
            data_0605C860 = (data_0605C860 - 1) & 31;
            data_0605C86C = (data_0605C86C - 1) & 7;
            data_0605F0F2++;
        }
    }
}

void direction_to_angles_2(Vector *place, s16 *to)
{
    s32 y2;

    *to = slAtan(place->x, place->z);
    y2 = place->y;
    to[1] = -slAtan(slSquart((s16)((u32)place->x >> 16) * (s16)((u32)place->x >> 16) + (s16)((u32)place->z >> 16) * (s16)((u32)place->z >> 16)) * 0x10000, y2);
}
