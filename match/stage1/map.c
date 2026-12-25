/* Map */
#include "stage.h"

extern s16 data_0605C9C4, data_0605C86C, data_0605C97C, data_0605C9BA, data_0605C9BE, data_0605CAF2, data_0605F0F2, data_0605C9B6, data_0605DEF0;
extern s16 data_0605EF3A, highest_y, room, stage;
extern s32 data_0605C868, data_0605EF68, data_0605C9D4, data_0605CAEC, data_0605EF3C, data_0605EFA8;
extern u16 data_0605C860, data_0605C9E8, data_0605DE64, data_0605EF6C, camera;
extern Player player;
extern Camera cameras[4];
extern u8 data_0605C980[], view_matrix[];
extern void load_map_square(), follow_map(), slCurRpara(), slDispCenterR(), slGetMatrix(), slGetTranslate(), slLoadMatrix(), slLoadTranslate();
extern void slLookR(), slRotX(), slScale(), slScrMatConv(), slScrMatSet(), slTranslate(), slUnitMatrix();
extern s32 slAtan(), slSquart(), slConvert3Dto2D();

s32 get_ground_type(Vector *at)
{
    s8 *types = (s8 *) 0x26C000;
    s32 x, z;

    x = (at->x >> 22) & 255;
    z = (-at->z >> 15) & 0x7F80;
    x -= 64;
    if (x >= 0 && x <= 128) {
        z -= 0x2000;
        if (z >= 0 && z <= 0x4000)
            return types[z | x];
    }
    return data_0605C9C4;
}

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

void load_map_around(void)
{
    s16 value3[12] = {-192, -192, -256, -384, -256, -512, -512, -512, -512, -512, -512, -512};
    s32 i, value, value2, j;

    follow_map();
    data_0605C9B6 = (player.position.x >> 25) & 31;
    data_0605EF3A = (player.position.z >> 25) & 31;
    *((s16 *)(&data_0605C9E8)) = (data_0605C9BA = data_0605C9B6 - 3);
    *((s16 *)(&data_0605DE64)) = (data_0605C97C = data_0605EF3A - 3);
    for (i = 0; i <= 6; i++) {
        value = *((s16 *)(&data_0605C9E8));
        value2 = data_0605C9BA;
        for (j = 0; j <= 6; j++)
            load_map_square(value++ & 31, *((s16 *)(&data_0605DE64)) & 31, value2++ & 7, data_0605C97C & 7);
        (*((s16 *)(&data_0605DE64)))++;
        data_0605C97C++;
    }
    if (player.position.x & 0x1000000) {
        i = 4;
        value = -1;
    } else {
        i = -4;
        value = 1;
    }
    *((s16 *)(&data_0605C9E8)) = (*((s16 *)(&data_0605C860)) = data_0605C9B6 + i);
    if (player.position.z & 0x1000000) {
        i = 4;
        value2 = -1;
    } else {
        i = -4;
        value2 = 1;
    }
    *((s16 *)(&data_0605DE64)) = (*((s16 *)(&data_0605EF6C)) = data_0605EF3A + i);
    for (i = 0; i <= 7; i++) {
        load_map_square(*((s16 *)(&data_0605C9E8)) & 31, *((s16 *)(&data_0605DE64)) & 31, *((s16 *)(&data_0605C9E8)) & 7, *((s16 *)(&data_0605DE64)) & 7);
        load_map_square(*((s16 *)(&data_0605C860)) & 31, *((s16 *)(&data_0605EF6C)) & 31, *((s16 *)(&data_0605C860)) & 7, *((s16 *)(&data_0605EF6C)) & 7);
        *((s16 *)(&data_0605C9E8)) += value;
        *((s16 *)(&data_0605EF6C)) += value2;
    }
    data_0605C9B6 = (data_0605EF3A = 0);
    data_0605CAF2 = (data_0605F0F2 = 0);
    data_0605C9BA = (*((u16 *)(&data_0605C86C)) = 0);
    data_0605C97C = (*((u16 *)(&data_0605C9BE)) = 0);
    *((s16 *)(&data_0605C9E8)) = (*((s16 *)(&data_0605C860)) = 0);
    data_0605CAF2 = (data_0605F0F2 = (*((s16 *)(&data_0605DE64)) = (*((s16 *)(&data_0605EF6C)) = 0)));
    if (stage == 4)
        highest_y = value3[room];
    else if (stage == 3)
        highest_y = -2304;
    else
        highest_y = -2048;
    if (stage == 3)
        data_0605DEF0 = 512;
    else
        data_0605DEF0 = 0;
}

void direction_to_angles_2(Vector *place, s16 *to)
{
    s32 y2;

    *to = slAtan(place->x, place->z);
    y2 = place->y;
    to[1] = -slAtan(slSquart((s16)((u32)place->x >> 16) * (s16)((u32)place->x >> 16) + (s16)((u32)place->z >> 16) * (s16)((u32)place->z >> 16)) * 0x10000, y2);
}

void draw_ground(s32 matrix, s32 value)
{
    Vector place, place2;

    slCurRpara(0);
    slLoadMatrix(data_0605C980);
    slScrMatSet();
    slLoadMatrix(view_matrix);
    if (value) {
        if (stage != 4 && stage != 6)
            slTranslate(0, 0, 0x40000000);
        else
            slTranslate(0x10000000, 0, 0x30000000);
        slScale(0x40000, 0x10000, 0x40000);
        slRotX(-0x4000);
    } else {
        slUnitMatrix(0);
        slTranslate(0, 0, -0x80000);
    }
    slScrMatConv();
    slGetMatrix(data_0605C980);
    slCurRpara(1);
    slLookR(0, 0);
    slDispCenterR(data_0605CAEC, data_0605EF3C);
    slLoadMatrix(matrix);
    slGetTranslate(&place);
    place.y = 0;
    slLoadTranslate(place.x, 0, place.z);
    place.y = 0;
    place.z = 0;
    place.x = 0x40000000;
    slConvert3Dto2D(&place, &place2);
    if (stage != 3) {
        place2.y += 114;
        if (place2.y > 512)
            place2.y = 512;
    } else
        place2.y -= 256;
    data_0605CAEC = cameras[camera].yaw * 2048 + data_0605C9D4;
    if (stage != 3) {
        data_0605EF3C = place2.y * 0x10000 + data_0605EFA8;
        data_0605C9D4 += 0x4000;
        if (stage == 5) {
            data_0605EF3C += 0x40000;
            data_0605C9D4 += 0x4000;
        }
    } else
        data_0605EF3C = cameras[camera].roll * 2048 + data_0605EFA8 - 0x500000;
}
