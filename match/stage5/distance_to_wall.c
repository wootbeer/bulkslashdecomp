/* by itself: its declarations differ from the others' */
#include "stage.h"

extern s32 angles_to_vector();
extern s32 check_map();
extern u32 slSquart();

s32 distance_to_wall(Vector *a0, s16 a1, s16 a2)
{
    s32 v15;
    Vector local;
    struct { s32 f0; s32 f4; s32 f8; s16 f12; s16 f14; s16 f16; } local12;

    angles_to_vector(a1, a2, 0x100000, &local12);
    local.x = a0->x;
    local.y = a0->y;
    local.z = a0->z;
    for (v15 = 0; v15 <= 31; v15++) {
        local.x = local.x + local12.f0;
        local.y += local12.f4;
        local.z += local12.f8;
        if (check_map(&local))
            break;
    }
    if (local12.f0 < 0)
        local.x = local.x - local12.f0;
    if (local12.f4 < 0)
        local.y -= local12.f4;
    if (local12.f8 < 0)
        local.z -= local12.f8;
    local12.f12 = (u32)((local.x & -0x100000) - a0->x) >> 16;
    local12.f14 = (u32)((local.y & -0x100000) - a0->y) >> 16;
    local12.f16 = (u32)((local.z & -0x100000) - a0->z) >> 16;
    return slSquart((s16)local12.f12 * (s16)local12.f12 + (s16)local12.f14 * (s16)local12.f14 + (s16)local12.f16 * (s16)local12.f16) * 0x10000;
}


