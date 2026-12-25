/* by itself: its declarations differ from the others' */
#include "stage.h"
#define INT(x) ((x) >> 16)
extern s32 check_off_map(), side_of_direction(), side_of_x(), side_of_z(), limit_by_square(), nearest_point_of_square();
s32 collide_with_map(Vector *place, Vector *speed, u16 radius, u16 height)
{
    s16 near[2];
    s32 limits[4];
    Vector to, at;
    s16 xs[256], zs[256];
    s16 sides, i, width, depth, left, front;
    s16 *where;
    s32 reach, ceiling, ground;
    s16 count, side, x, z, dz, square;
    s32 distance;

    sides = 0;
    reach = radius * radius;
    count = 0;
    for (i = 0; i < 4; i++)
        limits[i] = 0;
    to.x = place->x + speed->x;
    to.z = place->z + speed->z;
    to.y = place->y;
    left = INT(to.x) - radius & -16;
    front = INT(to.z) - radius & -16;
    width = (INT(to.x) + radius + 15 & -16) - left;
    depth = (INT(to.z) + radius + 15 & -16) - front;
    for (z = front, dz = front - INT(to.z) + 8; dz < front - INT(to.z) + depth + 8; z += 16, dz += 16)
        for (x = left, i = left - INT(to.x) + 8; i < left - INT(to.x) + width + 8; x += 16, i += 16) {
            at.x = x << 16;
            at.z = z << 16;
            if (check_off_map(&at))
                square = 0;
            else {
                where = &height_map[(u8)(x >> 4) + (z << 4 & 0xFF00)];
                square = *where;
            }
            if (square) {
                if (to.y - (height << 16) < (s16)((square & 0x7F00) >> 8) * -0x100000 && to.y + (height << 16) > ((s16)((square & 0x7F00) >> 8) + (square & 127)) * -0x100000) {
                    side = side_of_direction(i, dz);
                    if (!limit_by_square(side, i, dz, reach, limits)) {
                        xs[count] = i;
                        zs[count] = dz;
                        count++;
                        sides |= 1 << side;
                    }
                }
            }
        }
    if (sides != 15) {
        if ((sides & 5) == 5) {
            speed->z = limits[2] = limits[0] = 0;
            for (i = 0; i < count; i++) {
                side = side_of_x(xs[i], zs[i]);
                if (!limit_by_square(side, xs[i], zs[i], reach, limits))
                    sides |= 1 << side;
            }
        }
        if ((sides & 10) == 10) {
            speed->x = limits[3] = limits[1] = 0;
            for (i = 0; i < count; i++) {
                side = side_of_z(xs[i], zs[i]);
                if (!limit_by_square(side, xs[i], zs[i], reach, limits))
                    sides |= 1 << side;
            }
        }
    }
    speed->x += limits[1] + limits[3];
    speed->z += limits[0] + limits[2];
    if (sides == 15)
        speed->x = speed->z = 0;
    ceiling = 0;
    ground = 0;
    reach = (radius - 3) * (radius - 3);
    to.x = place->x + speed->x;
    to.z = place->z + speed->z;
    left = INT(to.x) - radius & -16;
    front = INT(to.z) - radius & -16;
    width = (INT(to.x) + radius + 15 & -16) - left;
    depth = (INT(to.z) + radius + 15 & -16) - front;
    for (z = front, dz = front - INT(to.z) + 8; dz < front - INT(to.z) + depth + 8; z += 16, dz += 16)
        for (x = left, i = left - INT(to.x) + 8; i < left - INT(to.x) + width + 8; x += 16, i += 16) {
            at.x = x << 16;
            at.z = z << 16;
            if (check_off_map(&at))
                square = 0;
            else {
                where = &height_map[(u8)(x >> 4) + (z << 4 & 0xFF00)];
                square = *where;
            }
            if (square) {
                square = *where;
                side = side_of_direction(i, dz);
                nearest_point_of_square(side, i, dz, near);
                distance = near[0] * near[0];
                distance += near[1] * near[1];
                if ((u32)distance < reach) {
                    if (((s16)(square >> 8) + (square & 255)) * -0x100000 < ground)
                        ground = ((s16)(square >> 8) + (square & 255)) * -0x100000;
                    if (square & 0xFF00)
                        if ((s16)(square >> 8) * -0x100000 < ceiling)
                            ceiling = (s16)(square >> 8) * -0x100000;
                }
            }
        }
    to.y = place->y + speed->y;
    square = 0;
    if ((height << 16) + place->y <= ground && (height << 16) + to.y >= ground) {
        place->y += ground - ((height << 16) + place->y);
        speed->y = 0;
    } else if ((height << 16) + to.y < ground || to.y - (height << 16) >= ceiling)
        square = -0x8000;
    if (place->y - (height << 16) >= ceiling && to.y - (height << 16) <= ceiling) {
        place->y += ceiling - (place->y - (height << 16));
        speed->y = 0;
    }
    if (to.y + (height << 16) >= 0) {
        place->y = -(height << 16);
        speed->y = 0;
        square &= 0x7FFF;
    }
    return square | sides;
}



