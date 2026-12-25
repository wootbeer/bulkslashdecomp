/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s16 stage, highest_y;
#define INT(x) ((s16)((x) >> 16))
typedef struct { s32 x, z; } Spot;
extern s32 slMulFX(), slDivFX(), slSquartFX(), push_from_corner(), check_off_map(), get_ground_type();
s32 push_player_from_walls(Vector *place, Vector *push, s32 along_x, s32 water)
{
    Spot found[9];
    Vector to, at;
    s8 around[32];
    s16 edges[16][4] = {
        { 0 }, { 0 }, { 0 }, { 0 }, { 0 }, { 0 }, { 0 }, { 0 }, { 0 }, { 0 },
        { 16, 0, -1, 1 }, { 16, 16, -1, -1 }, { 0 }, { 0 }, { 0, 0, 1, 1 }, { 0, 16, 1, -1 }
    };
    Spot part, corner;
    s32 x, z, top, bottom, y, hit;
    s16 i, j, n, count;
    s32 stuck;

    push->x = push->y = push->z = 0;
    at.x = place->x - 0x200000;
    at.z = place->z - 0x200000;
    x = ((u32)at.x >> 16 & 0xFF0) >> 4;
    z = ((u32)at.z >> 16 & 0xFF0) << 4;
    y = INT(-place->y);
    n = 0;
    for (i = 0; i < 5; i++) {
        for (j = 0; j < 5; j++) {
            if (check_off_map(&at)) {
                top = 0;
                bottom = 0;
            } else {
                top = (height_map + x)[z];
                bottom = (top & 0x7F00) >> 4;
                top = (top & 127) * 16;
                top += bottom;
            }
            around[n] = 0;
            if (y >= bottom && y < top)
                around[n] = 1;
            if (!around[n] && water && (u8)get_ground_type(&at) == 0xC0)
                around[n] = 1;
            x = (u8)(x + 1);
            at.x += 0x100000;
            n++;
        }
        x = (u8)(x - 5);
        z = (u16)(z + 256);
        at.x -= 0x500000;
        do {
            along_x = at.z;
            at.z = along_x + 0x100000;
        } while (0);
    }
    for (i = 1; i < 4; i++)
        for (j = 1; j < 4; j++) {
            top = (s16)(i * 5 + j);
            if (!around[top] && (around[top - 1] && around[top + 1] || around[top - 5] && around[top + 5]))
                around[top]++;
        }
    for (i = 1; i < 4; i++)
        for (j = 1; j < 4; j++) {
            top = (s16)(i * 5 + j);
            if (i > 0 && i < 4 && j > 0 && j < 4) {
                if (around[top]) {
                    y = 0;
                    hit = 0;
                    if (around[top - 1] && !around[top + 1])
                        hit |= 0x82;
                    if (!around[top - 1] && around[top + 1])
                        hit |= 0x83;
                    if (around[top - 5] && !around[top + 5])
                        y |= 0x88;
                    if (!around[top - 5] && around[top + 5])
                        y |= 0x8C;
                    if ((s8)hit < 0 && (s8)y < 0) {
                        around[top] = 0; around[top] |= hit; around[top] |= y;
                    }
                }
            } else if (!around[top])
                around[top] = -128;
        }
    to.x = place->x;
    to.z = place->z;
    part.x = to.x - (place->x - 0x200000 & -0x100000);
    part.z = to.z - (place->z - 0x200000 & -0x100000);
    stuck = 0;
    count = 0;
    corner.z = 0x100000;
    for (i = 1; i < 4; i++) {
        corner.x = 0x100000;
        for (j = 1; j < 4; j++) {
            top = around[i * 5 + j];
            if (top < 0) {
                top &= 15;
                n = push_from_corner(&part, &corner, edges[top], &found[count]);
                if (n > 0)
                    stuck = 1;
                if (n < 0)
                    count++;
            }
            corner.x += 0x100000;
        }
        corner.z += 0x100000;
    }
    to.x = corner.x = part.x + (place->x - 0x200000 & -0x100000);
    to.z = corner.z = (place->z - 0x200000 & -0x100000) + part.z;
    part.x = (s16)(INT(to.x - (place->x & -0x100000)) >> 4);
    part.z = (s16)(INT(to.z - (place->z & -0x100000)) >> 4);
    top = (s16)(part.x + part.z * 5 + 12);
    part.x = to.x & 0xFFFFF;
    part.z = to.z & 0xFFFFF;
    if (!around[top]) {
        if (around[top - 1] > 0)
            to.x -= part.x - 0x100000;
        if (around[top + 1] > 0)
            to.x -= part.x;
        if (around[top - 5] > 0)
            to.z += 0x100000 - part.z;
        if (around[top + 5] > 0)
            to.z -= part.z;
    }
    if (!stuck && count) {
        corner.x = to.x - corner.x;
        corner.z = to.z - corner.z;
        for (i = 0; i < count; i++) {
            found[i].x -= corner.x;
            found[i].z -= corner.z;
            hit = slMulFX(found[i].x, found[i].x) + slMulFX(found[i].z, found[i].z);
            if (hit < 0x1000000) {
                hit = slDivFX(slSquartFX(hit), 0x100000) - 0x10000;
                to.x -= slMulFX(hit, found[i].x);
                to.z -= slMulFX(hit, found[i].z);
                break;
            }
        }
    }
    part.x = (s16)(INT(to.x - (place->x & -0x100000)) >> 4);
    part.z = (s16)(INT(to.z - (place->z & -0x100000)) >> 4);
    top = (s16)(part.x + part.z * 5 + 12);
    part.x = to.x & 0xFFFFF;
    part.z = to.z & 0xFFFFF;
    hit = 0;
    if (around[top]) {
        if (!around[top - 1])
            to.x -= 0x100000;
        else if (!around[top + 1])
            to.x += 0x200000;
        else if (!around[top - 5])
            to.z -= 0x100000;
        else if (!around[top + 5])
            to.z += 0x200000;
        else
            hit = -1;
    }
    push->x = to.x - place->x;
    push->z = to.z - place->z;
    if (!hit && (push->x | push->z))
        hit = 1;
    return hit;
}



