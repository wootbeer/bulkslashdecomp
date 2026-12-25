/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Player player;
extern u16 data_0605C860;
extern s32 data_0605C864;
extern s32 data_0605C868;
extern u16 data_0605C86C;
extern s32 data_0605C974;
extern s16 data_0605C97C;
extern s16 data_0605C9B2;
extern s16 data_0605C9B6;
extern s16 data_0605C9BA;
extern u16 data_0605C9BE;
extern u16 data_0605C9E8;
extern s16 data_0605CAF2;
extern s16 data_0605DE62;
extern u16 data_0605DE64;
extern s16 data_0605EF3A;
extern s32 data_0605EF68;
extern u16 data_0605EF6C;
extern s16 data_0605F0F2;
void follow_map(void){
    s32 x, z, moved, d, near;
    s16 v96, v102;

    moved = 0;
    x = player.position.x & 0x3E000000;
    z = near = player.position.z & 0x3E000000;
    d = x - data_0605C974;
    if (d) {
        data_0605C974 = x;
        data_0605C9B2 = !(d & 0x4000000) ? data_0605C9B2 + 1 : data_0605C9B2 - 1;
    }
    near -= data_0605C864;
    if (near) {
        data_0605C864 = z;
        data_0605DE62 = !(near & 0x4000000) ? data_0605DE62 + 1 : data_0605DE62 - 1;
    }
    if (data_0605C9B2 > 7)
        data_0605C9B2 -= 8;
    else if (data_0605C9B2 < 0)
        data_0605C9B2 += 8;
    if (data_0605DE62 > 7)
        data_0605DE62 -= 8;
    else if (data_0605DE62 < 0)
        data_0605DE62 += 8;
    data_0605C9B6 = x >> 25;
    data_0605EF3A = z >> 25;
    near = player.position.x + 0x1000000 & 0x3E000000;
    d = near - data_0605EF68;
    if (d)
        data_0605EF68 = near;
    moved |= d;
    near = player.position.z + 0x1000000 & 0x3E000000;
    d = near - data_0605C868;
    if (d)
        data_0605C868 = near;
    if (d | moved) {
        v96 = player.position.x & 0x1000000 ? 4 : -4;
        v102 = player.position.z & 0x1000000 ? 4 : -4;
        data_0605C9BA = data_0605C86C = v96 + data_0605C9B6 & 7;
        data_0605C97C = data_0605C9BE = v102 + data_0605EF3A & 7;
        data_0605C9E8 = data_0605C860 = (x >> 25) + v96 & 31;
        data_0605DE64 = data_0605EF6C = (z >> 25) + v102 & 31;
        data_0605CAF2 = (v102 > 0 ? -8 : 8);
        data_0605F0F2 = (v96 <= 0 ? 8 : -8);
    }
}

