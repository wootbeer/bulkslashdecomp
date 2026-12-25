/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 slMulFX();
extern u32 slSquart();
s32 check_ball_cylinder(Vector *point, u16 radius, u16 along_z, Matrix *cylinder, u16 *size, Vector *push)
{
    Vector half;
    s16 from[3], to[3];
    s32 reach, gap;
    s32 limit;
    s32 x, y, z, from_x, from_y, from_z;
    s32 px, py, pz;
    s32 length, sum;
    float along;
    s16 dx, dy, dz;
    s32 distance;

    reach = (s16)(size[0] > size[1] ? size[0] + radius : size[1] + radius);
    gap = cylinder->place.x - point->x;
    if (gap < 0)
        gap = -gap;
    if (gap >> 16 > reach)
        return -1;
    gap = cylinder->place.y - point->y;
    if (gap < 0)
        gap = -gap;
    if (gap >> 16 > reach)
        return -1;
    gap = cylinder->place.z - point->z;
    if (gap < 0)
        gap = -gap;
    if (gap >> 16 > reach)
        return -1;
    if (!along_z) {
        half.x = slMulFX(cylinder->m[1][0], size[1] + radius << 16);
        half.y = slMulFX(cylinder->m[1][1], size[1] + radius << 16);
        half.z = slMulFX(cylinder->m[1][2], size[1] + radius << 16);
    } else {
        half.x = slMulFX(cylinder->m[0][0], size[0] + radius << 16);
        half.y = slMulFX(cylinder->m[0][1], size[0] + radius << 16);
        half.z = slMulFX(cylinder->m[0][2], *size++ + radius << 16);
    }
    limit = (s16)(radius + *size);
    from[0] = -half.x + cylinder->place.x >> 16;
    from[1] = -half.y + cylinder->place.y >> 16;
    from[2] = -half.z + cylinder->place.z >> 16;
    to[0] = half.x + cylinder->place.x >> 16;
    to[1] = half.y + cylinder->place.y >> 16;
    to[2] = half.z + cylinder->place.z >> 16;
    x = to[0];
    from_x = from[0];
    x -= from_x;
    y = to[1];
    from_y = from[1];
    y -= from_y;
    z = to[2];
    from_z = from[2];
    z -= from_z;
    length = x * x + y * y + z * z;
    if (length) {
        px = point->x >> 16;
        sum = (px - from_x) * x;
        py = point->y >> 16;
        sum += py * y;
        sum -= from_y * y;
        pz = point->z >> 16;
        sum += pz * z;
        sum -= from_z * z;
        along = (float)(sum) / (float)length;
        if (along > 0 && along < 1) {
            dx = from_x + along * x - px;
            dy = from_y + along * y - py;
            dz = from_z + along * z - pz;
            distance = (s16)slSquart(dx * dx + dy * dy + dz * dz);
            if (distance < limit) {
                push->x = (dx << 16) / distance;
                push->y = (dy << 16) / distance;
                push->z = (dz << 16) / distance;
                limit -= distance;
                return (s16)limit;
            }
        }
    }
    return -1;
}











