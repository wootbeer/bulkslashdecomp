/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct { FIXED x, y; } FlatPoint;
extern s16 *height_map;
extern s32 push_from_corner(), slDivFX(), slMulFX(), slSquartFX();
s32 push_out_of_walls(Vector *object, Vector *push)
{
    FlatPoint touched[9];
    Vector place;
    s8 blocked[30];
    s16 corners[16][4] = {
        { 0 }, { 0 }, { 0 }, { 0 }, { 0 }, { 0 }, { 0 }, { 0 }, { 0 }, { 0 },
        { 16, 0, -1, 1 }, { 16, 16, -1, -1 }, { 0 }, { 0 }, { 0, 0, 1, 1 }, { 0, 16, 1, -1 }
    };
    FlatPoint offset, square;
    u8 x;
    u16 z;
    s16 row, column, k, touches;
    s16 y;
    s16 low;
    s32 n, distance, pushed;

    push->x = push->y = push->z = 0;
    x = ((u32)(object->x - 0x200000) >> 16 & 0xFF0) >> 4;
    z = ((u32)(object->z - 0x200000) >> 16 & 0xFF0) << 4;
    y = -object->y >> 16;
    k = 0;
    for (row = 0; row < 5; row++) {
        for (column = 0; column < 5; column++) {
            n = (height_map + x)[z];
            low = n & 0x7F00;
            low = (u32)low >> 4;
            n &= 127;
            n = n * 16 + low;
            blocked[k] = 0;
            if (y >= low && y < n)
                blocked[k] = 1;
            x++;
            k++;
        }
        x -= 5;
        z += 256;
    }
    for (row = 1; row < 4; row++) {
        for (column = 1; column < 4; column++) {
            n = (s16)(row * 5 + column);
            if (!blocked[n] && ((blocked[n - 1] && blocked[n + 1]) || (blocked[n - 5] && blocked[n + 5])))
                blocked[n]++;
        }
    }
    for (row = 1; row < 4; row++) {
        for (column = 1; column < 4; column++) {
            n = (s16)(row * 5 + column);
            if (row > 0 && row < 4 && column > 0 && column < 4) {
                if (blocked[n]) {
                    y = 0;
                    k = 0;
                    if (blocked[n - 1] && !blocked[n + 1])
                        k |= 0x82;
                    if (!blocked[n - 1] && blocked[n + 1])
                        k |= 0x83;
                    if (blocked[n - 5] && !blocked[n + 5])
                        y |= 0x88;
                    if (!blocked[n - 5] && blocked[n + 5])
                        y |= 0x8C;
                    if ((s8)k < 0 && (s8)y < 0)
                        blocked[n] = k | y;
                }
            } else if (!blocked[n])
                blocked[n] = -128;
        }
    }
    place.x = object->x;
    place.z = object->z;
    offset.x = place.x - ((object->x - 0x200000) & -0x100000);
    offset.y = place.z - ((object->z - 0x200000) & -0x100000);
    pushed = 0;
    touches = 0;
    square.y = 0x100000;
    for (row = 1; row < 4; row++) {
        square.x = 0x100000;
        for (column = 1; column < 4; column++) {
            n = blocked[row * 5 + column];
            if (n < 0) {
                n &= 15;
                k = push_from_corner(&offset, &square, corners[n], &touched[touches]);
                if (k > 0)
                    pushed = 1;
                if (k < 0)
                    touches++;
            }
            square.x += 0x100000;
        }
        square.y += 0x100000;
    }
    place.x = square.x = offset.x + ((object->x - 0x200000) & -0x100000);
    place.z = square.y = offset.y + ((object->z - 0x200000) & -0x100000);
    offset.x = (s16)((place.x - (object->x & -0x100000)) >> 16 >> 4);
    offset.y = (s16)((place.z - (object->z & -0x100000)) >> 16 >> 4);
    n = (s16)(offset.x + offset.y * 5 + 12);
    offset.x = place.x & 0xFFFFF;
    offset.y = place.z & 0xFFFFF;
    if (!blocked[n]) {
        if (blocked[n - 1] > 0)
            place.x += 0x100000 - offset.x;
        if (blocked[n + 1] > 0)
            place.x -= offset.x;
        if (blocked[n - 5] > 0)
            place.z += 0x100000 - offset.y;
        if (blocked[n + 5] > 0)
            place.z -= offset.y;
    }
    if (!pushed && touches) {
        square.x = place.x - square.x;
        square.y = place.z - square.y;
        for (row = 0; row < touches; row++) {
            touched[row].x -= square.x;
            touched[row].y -= square.y;
            distance = slMulFX(touched[row].x, touched[row].x);
            distance += slMulFX(touched[row].y, touched[row].y);
            if (distance < 0x1000000) {
                distance = slDivFX(slSquartFX(distance), 0x100000) - 0x10000;
                place.x -= slMulFX(distance, touched[row].x);
                place.z -= slMulFX(distance, touched[row].y);
                break;
            }
        }
    }
    offset.x = (s16)((place.x - (object->x & -0x100000)) >> 16 >> 4);
    offset.y = (s16)((place.z - (object->z & -0x100000)) >> 16 >> 4);
    n = (s16)(offset.x + offset.y * 5 + 12);
    offset.x = place.x & 0xFFFFF;
    offset.y = place.z & 0xFFFFF;
    k = 0;
    if (blocked[n]) {
        if (!blocked[n - 1])
            place.x -= 0x100000;
        else if (!blocked[n + 1])
            place.x += 0x200000;
        else if (!blocked[n - 5])
            place.z -= 0x100000;
        else if (!blocked[n + 5])
            place.z += 0x200000;
        else
            k = -1;
    }
    push->x = place.x - object->x;
    push->z = place.z - object->z;
    if (!k && (push->x | push->z))
        k = 1;
    return k;
}


