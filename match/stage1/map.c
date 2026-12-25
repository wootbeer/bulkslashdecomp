/* Map */
#include "stage.h"

typedef struct { s16 x, height, z; u16 kind; } Placed;
typedef struct { s32 heights; s8 x, z, width, depth; } Shape;
typedef struct { u16 count; s16 number, x, z; Placed buildings[15]; } MapSquare;
extern struct { s16 width, height, depth; } building_sizes[];
extern s16 data_0605C9C4, stage, highest_y, data_0605C86C, data_0605C97C, data_0605C9BA, data_0605C9BE, data_0605CAF2, data_0605F0F2;
extern s16 data_0605C9B6, data_0605DEF0, data_0605EF3A, room, data_0605A750, data_0605C9B2, data_0605C9B4, data_0605C9BC, data_0605C9C2;
extern s16 data_0605C9C6, data_0605C9CC, data_0605C9E4, data_0605DE60, data_0605DE62, data_0605F0F6, data_0605F0F8, view_distance, data_0605DEEE;
extern s16 room_shown;
extern s32 data_0605C868, data_0605EF68, data_0605C9D4, data_0605CAEC, data_0605EF3C, data_0605EFA8;
extern u16 data_0605C860, data_0605C9E8, data_0605DE64, data_0605EF6C, camera;
extern Player player;
extern u8 building_hidden[], data_0605C980[];
extern MapSquare *data_0605A218;
extern Camera cameras[4];
extern Matrix view_matrix;
extern void load_map_square(), follow_map(), slLoadMatrix(), slTranslate(), slCurRpara(), slDispCenterR(), slGetMatrix(), slGetTranslate();
extern void slLoadTranslate(), slLookR(), slRotX(), slScale(), slScrMatConv(), slScrMatSet(), slUnitMatrix(), sl16MapRA();
extern s32 slAtan(), slSquart(), slConvert3Dto2D(), slCos(), slMulFX(), place_objects_around();

s32 get_ground_type(at)
    Vector *at;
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

s32 check_off_map(position)
    Vector *position;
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

s32 check_map(Vector *place)
{
    s32 top, bottom, y, hit, x;
    s16 word;

    if (check_off_map(place)) {
        top = 0;
        bottom = 0;
        y = (s16)(-place->y >> 16);
    } else {
        x = (u8)((u32)place->x >> 20);
        y = (u32)place->z >> 12;
        y &= 0xFF00;
        top = height_map[y + x];
        bottom = (top & 0x7F00) >> 4;
        top = (top & 127) * 16;
        top += bottom;
        y = (s16)(-place->y >> 16);
    }
    if (stage == 3 && y < 0)
        y = 0;
    if ((s16)y < bottom)
        top = 0;
    word = y;
    y = top > word;
    hit = (word >= -highest_y) ? (1) : (y);
    top = hit;
    return top;
}

s32 get_map_height(place)
    Vector *place;
{
    s32 x, y;

    if (check_off_map(place))
        return 0;
    x = (u8)((u32)place->x >> 20);
    y = (u32)place->z >> 12;
    y &= 0xFF00;
    return height_map[y + x];
}

s32 check_map_old(Vector *place)
{
    s32 top, bottom, y, hit, x;
    s16 word;

    if (check_off_map(place)) {
        top = 0x7FFF;
        bottom = 0;
        y = (s16)(-place->y >> 16);
    } else {
        x = (u8)((u32)place->x >> 20);
        y = (u32)place->z >> 12;
        y &= 0xFF00;
        top = height_map[y + x];
        bottom = (top & 0x7F00) >> 4;
        top = (top & 127) * 16;
        top += bottom;
        y = (s16)(-place->y >> 16);
    }
    if (stage == 3 && y < 0)
        y = 0;
    if ((s16)y < bottom)
        top = 0;
    word = y;
    y = top > word;
    hit = (word >= -highest_y) ? (1) : (y);
    top = hit;
    return top;
}

void put_building(s16 *to, Placed *placed)
{
    u16 *from;
    s16 *line;
    Shape *shapes = (Shape *) 0x260000;
    u8 number;
    s32 x, z, along, across, height;
    u16 kind;

    kind = placed->kind;
    x = (u8)kind;
    number = x;
    kind &= 0xC000;
    if (shapes[number].heights < 0)
        return;
    from = (u16 *)(0x260800 + shapes[number].heights);
    to += ((placed->x >> 4) & 31) + ((placed->z << 4) & 0x1F00);
    height = (-placed->height << 4) & 0x7F00;
    switch (kind >> 14) {
    case 0:
        along = 1;
        across = 256;
        to += shapes[number].x + (shapes[number].z << 8);
        break;
    case 1:
        along = -256;
        across = 1;
        to += shapes[number].z + (~shapes[number].x << 8);
        break;
    case 2:
        along = -1;
        across = -256;
        to += ~shapes[number].x + (~shapes[number].z << 8);
        break;
    case 3:
        along = 256;
        across = -1;
        to += ~shapes[number].z + (shapes[number].x << 8);
        break;
    }
    z = shapes[number].depth - 1;
    do {
        line = to;
        x = shapes[number].width - 1;
        do {
            if ((u32)line <= 0x608FFFF) {
                kind = *(from++);
                if (kind)
                    *line = (kind + height) & 0x7FFF;
                line += along;
            }
        } while (x-- > 0);
        to += across;
    } while (z-- > 0);
}

void fill_map_heights(s32 x, s32 z, s32 width, s32 depth, u16 height)
{
    s32 i, column;

    x >>= 20;
    x &= 255;
    z = (z >> 12) & 0xFF00;
    do {
        i = width;
        column = x;
        do {
            (height_map + column)[z] = height;
            column++;
            column &= 255;
        } while (--i > 0);
        z += 256;
        z &= 0xFF00;
    } while (--depth > 0);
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

void init_map(void)
{
    s16 numbers[8] = {192, 0, 192, 0, 0, 0, 0, 0};
    u32 *list = (u32 *) 0x23D000;
    u32 *model;
    s32 *points;
    u32 value;
    s32 v, x, y, z;
    u16 i, j, number, first, square;

    for (i = 0; i < 256; i++) {
        value = *(list++);
        if (value - 0x23D000 > 0x13000 || value & 3)
            break;
        model = (u32 *)value;
        value = *(model++);
        if (value - 0x23D000 > 0x13000 || value & 3)
            break;
        points = (s32 *)value;
        value = *model;
        if (value > 2048)
            break;
        x = (y = (z = 0));
        for (j = 0; j < value; j++) {
            v = *(points++);
            if (v < 0)
                v = -v;
            if (x < v)
                x = v;
            v = *(points++);
            if (y > v)
                y = v;
            v = *(points++);
            if (v < 0)
                v = -v;
            if (z < v)
                z = v;
        }
        building_sizes[i].width = (x >> 16) + 64;
        building_sizes[i].height = y >> 17;
        building_sizes[i].depth = (z >> 16) + 64;
    }
    z = 0x2E00;
    first = 240;
    square = 0;
    for (i = 0; i < 16; i++) {
        x = 0x1000;
        number = first;
        for (j = 0; j < 16; j++) {
            data_0605A218[square].x = x;
            data_0605A218[square].z = z;
            data_0605A218[square].number = number;
            square++;
            number++;
            x += 512;
        }
        z -= 512;
        first -= 16;
    }
    i = 0;
    load_map_around();
    data_0605C9C4 = numbers[stage];
    data_0605C9B2 = (data_0605DE62 = 0);
    data_0605C9BC = (data_0605A750 = 0);
    data_0605DE60 = (data_0605F0F8 = 0);
    data_0605C9E4 = (data_0605C9C6 = 0);
    data_0605F0F6 = (data_0605C9C2 = 0);
    data_0605C9CC = (data_0605C9B4 = 0);
    data_0605CAF2 = (data_0605F0F2 = 0);
    for (j = 0; j < 256; j++)
        building_hidden[j] = i;
}

void direction_to_angles_2(Vector *place, s16 *to)
{
    s32 y2;

    *to = slAtan(place->x, place->z);
    y2 = place->y;
    to[1] = -slAtan(slSquart((s16)((u32)place->x >> 16) * (s16)((u32)place->x >> 16) + (s16)((u32)place->z >> 16) * (s16)((u32)place->z >> 16)) * 0x10000, y2);
}

s32 get_horizon(s32 matrix)
{
    u16 camera2;
    s32 product, y2, y3;
    Vector place, place2;

    camera2 = camera;
    slLoadMatrix(matrix);
    slTranslate(0, -cameras[camera2].position.y, 0);
    place.x = (product = slMulFX((0x400000 - cameras[camera2].position.y) * 4, slCos(cameras[camera2].roll)));
    place.y = 0;
    place.z = 0;
    slConvert3Dto2D(&place, &place2);
    place.x = product + 0x1000000;
    y2 = place2.y;
    slConvert3Dto2D(&place, &place2);
    y3 = place2.y;
    camera2 = 0;
    if (y2 - y3 >= 1)
        camera2 = 1;
    return camera2;
}

void draw_ground(s32 matrix, s32 value)
{
    Vector place, place2;

    slCurRpara(0);
    slLoadMatrix(data_0605C980);
    slScrMatSet();
    slLoadMatrix((u8 *)(&view_matrix));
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

void room_task(void)
{
    u8 pictures[2][6][16] = {{{128, 129, 144, 144, 144, 144, 144, 144, 144, 144, 144, 144, 144, 144, 144, 144}, {144, 144, 132, 133, 144, 144, 144, 144, 144, 144, 144, 144, 144, 144, 144, 144}, {144, 144, 144, 144, 130, 131, 144, 144, 144, 144, 144, 144, 144, 144, 144, 144}, {144, 144, 144, 144, 144, 144, 134, 135, 144, 144, 144, 144, 144, 144, 144, 144}, {144, 144, 144, 144, 144, 144, 144, 144, 136, 137, 144, 144, 138, 139, 144, 144}, {144, 144, 144, 144, 144, 144, 144, 144, 144, 144, 140, 141, 144, 144, 142, 143}}, {{128, 129, 132, 133, 130, 131, 134, 135, 144, 144, 144, 144, 144, 144, 144, 144}, {144, 144, 144, 144, 144, 144, 144, 144, 136, 144, 144, 144, 144, 144, 144, 144}, {144, 144, 144, 144, 144, 144, 144, 144, 144, 137, 144, 144, 144, 144, 144, 144}, {144, 144, 144, 144, 144, 144, 144, 144, 144, 144, 140, 144, 144, 144, 144, 144}, {144, 144, 144, 144, 144, 144, 144, 144, 144, 144, 144, 141, 144, 144, 144, 144}, {144, 144, 144, 144, 144, 144, 144, 144, 144, 144, 144, 144, 138, 139, 142, 143}}};
    u8 rooms[2][16] = {{4, 4, 5, 5, 4, 4, 5, 5, 2, 2, 3, 3, 0, 0, 1, 1}, {5, 5, 5, 5, 1, 2, 3, 4, 0, 0, 0, 0, 0, 0, 0, 0}};
    s16 distances[6][2] = {{896, 2}, {1408, 4}, {1408, 4}, {1408, 4}, {1408, 4}, {1152, 3}};
    u16 x, z, square, plan;
    u8 hidden;

    if (room == room_shown)
        return;
    plan = stage != 4;
    for (z = 0; z < 16; z++) {
        for (x = 0; x < 4; x++) {
            if (room == rooms[plan][(z & 12) + x])
                hidden = 0;
            else
                hidden = 1;
            square = z * 16 + x * 4;
            building_hidden[square++] = hidden;
            building_hidden[square++] = hidden;
            building_hidden[square++] = hidden;
            building_hidden[square++] = hidden;
        }
    }
    if (stage == 6) {
        view_distance = distances[room][0];
        data_0605DEEE = distances[room][1];
    }
    load_map_around();
    sl16MapRA(pictures[plan][room]);
    room_shown = room;
    place_objects_around();
}
