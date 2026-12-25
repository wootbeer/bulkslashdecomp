/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s16 stage, highest_y;
extern s32 get_map_height();
#define ABS(x) ((x) >= 0 ? (x) : -(x))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define HEIGHT(square) ((((square) & 0x7F00) >> 4) + ((square) & 127) * 16)
s32 push_player_from_floor(Vector *place, Vector *push, s32 side)
{
    s32 at[3], corners[4][3], spot[3], first[3], second[3];
    s16 heights[4];
    s16 offsets[4][2] = { { 0, 0 }, { 16, 0 }, { 0, 16 }, { 16, 16 } };
    s16 around[4][2] = { { 0, -16 }, { -16, 0 }, { 16, 0 }, { 0, 16 } };
    s16 neighbours[9][2] = { { -16, 16 }, { 0, 16 }, { 16, 16 }, { -16, 0 }, { 0, 0 }, { 16, 0 }, { -16, -16 }, { 0, -16 }, { 16, -16 } };
    s16 pairs[2][2] = { { 0, 3 }, { 1, 2 } };
    s32 y, far, outside;
    s16 height, a, b, c, i;

    outside = 0;
    height = get_map_height(place);
    y = -((((height & 0x7F00) >> 4) + (height & 127) * 8) << 16);
    if (side >= 0) {
        if (y < place->y)
            return 0;
        at[1] = place->y + 0x100000;
    } else {
        if (y > place->y || !y) {
            if (abs((highest_y << 16) - place->y) > 0x400000)
                return 0;
            outside = 1;
        }
        at[1] = place->y - 0x100000;
    }
    at[0] = place->x - 0x80000;
    at[2] = place->z - 0x80000;
    if (!outside) {
        height = side >= 0 ? 0x7F7F : 0x7F00;
        for (i = 0; i < 4; i++) {
            corners[i][0] = offsets[i][0];
            corners[i][2] = offsets[i][1];
            spot[0] = (corners[i][0] << 16) + at[0];
            spot[2] = (corners[i][2] << 16) + at[2];
            a = get_map_height(spot) & height;
            corners[i][1] = -HEIGHT(a);
        }
        at[0] = (u32)at[0] >> 16 & 15;
        at[1] = (s16)(at[1] >> 16);
        at[2] = (u32)at[2] >> 16 & 15;
        if (abs(corners[0][1] - corners[3][1]) <= abs(corners[1][1] - corners[2][1])) {
            a = 0;
            b = at[0] >= at[2] ? 1 : 2;
            c = 3;
        } else {
            a = 1;
            b = at[0] + at[2] > 16 ? 0 : 3;
            c = 2;
        }
        height = MAX(-corners[a][1], -corners[b][1]);
        height = MAX(-corners[c][1], height);
        i = MIN(-corners[a][1], -corners[b][1]);
        i = MIN(-corners[c][1], i);
        height -= i;
        i = -i;
        if (side >= 0)
            i = (s16)(place->y >> 16) > i;
        else
            i = i > (s16)(place->y >> 16);
    }
    if (!height || ABS(height) > 32 || outside || i) {
        height = get_map_height(place);
        if (side >= 0) {
            y = -(HEIGHT(height) << 16);
            for (i = 0; i < 4; i++) {
                spot[0] = (around[i][0] << 16) + place->x;
                spot[2] = (around[i][1] << 16) + place->z;
                a = get_map_height(spot);
                heights[i] = -HEIGHT(a);
            }
            a = 0x1000;
            for (i = 0; i < 2; i++) {
                b = MAX(heights[pairs[i][0]], heights[pairs[i][1]]);
                if (a > b)
                    a = b;
            }
            if (y > a << 16)
                y = a << 16;
        } else {
            y = -((height & 0x7F00) << 12);
            if (outside)
                y = highest_y << 16;
        }
    } else {
        for (i = 0; i < 3; i++) {
            first[i] = corners[c][i] - corners[a][i];
            second[i] = corners[b][i] - corners[a][i];
        }
        spot[0] = first[1] * second[2] - first[2] * second[1];
        spot[1] = first[2] * second[0] - first[0] * second[2];
        spot[2] = first[0] * second[1] - first[1] * second[0];
        far = (corners[a][0] * spot[0] + corners[a][1] * spot[1] + corners[a][2] * spot[2] - at[0] * spot[0] - at[2] * spot[2]) / spot[1];
        y = far << 16;
    }
    height = 0;
    if (side >= 0) {
        far = place->y + 0x100000;
        if (far > y) {
            push->y = y - far;
            height = 1;
        }
    } else {
        far = place->y - 0x100000;
        if (far < y) {
            push->y = y - far;
            height = 1;
        }
    }
    return height;
}



