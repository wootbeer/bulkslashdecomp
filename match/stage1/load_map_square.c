/* by itself: its declarations differ from the others' */
#include "stage.h"
extern u8 building_hidden[];
extern s16 stage;
extern void put_building();
typedef struct { u16 count, room; u16 unknown[2]; u16 buildings[15][4]; } MapSquare;
extern MapSquare *data_0605A218;
void load_map_square(u16 a0, u16 a1, s32 a2, s32 a3){
    s16 *squares, *to, *row;
    s32 i, j, at;
    u16 count;

    a2 &= 7;
    a3 &= 7;
    squares = height_map + ((a2 << 5) + (a3 << 13));
    row = squares - 256;
    for (i = 0; i < 32; i++) {
        to = row += 256;
        for (j = 0; j < 32; j++)
            *to++ = 0;
    }
    a0 -= 8;
    a1 -= 8;
    if ((a0 | a1) <= 16) {
        at = (a0 & 15) + (~a1 & 15) * 16;
        if ((stage == 2 || stage == 3 || stage == 4 || stage == 6) && building_hidden[(s16)data_0605A218[at].room])
            return;
        a1 = data_0605A218[at].count;
        while (a1--)
            put_building(squares, data_0605A218[at].buildings[a1]);
    }
}

