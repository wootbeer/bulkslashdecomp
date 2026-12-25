/* Map */
#include "stage.h"

typedef struct { s16 x, height, z; u16 kind; } Placed;
typedef struct { u16 count; s16 number, x, z; Placed buildings[15]; } MapSquare;
typedef struct { s16 f0; s16 f2; s16 f4; } Of_data_06063B40;
extern struct { s16 width, height, depth; } data_06063B40[];
extern s16 room, ceiling_heights[], highest_y, data_06063B32, data_060639AC, data_0606397A, data_06062930, data_060628A4, data_06061532;
extern s16 data_06061428, data_060613FA, data_060613F6, data_060613BC, data_060612A0, data_0605F190, data_060613F2, data_060613F4, data_060613FC;
extern s16 data_06061402, data_06061406, data_0606140C, data_06061424, data_060628A0, data_060628A2, data_06063B36, data_06063B38, view_distance;
extern s16 room_shown, data_0606292E;
extern u8 data_060612B0[], view_matrix[], data_060613C0[];
extern MapSquare *data_0605E668;
extern u16 data_060613FE, data_060612AC, data_0606E88C;
extern Player player;
extern s8 object_destroyed[];
extern s32 data_060639E8, data_0606397C, data_0606152C, data_06061414;
extern Camera cameras[4];
extern s32 check_map(), check_off_map(), slConvert3Dto2D(), start_color_fade(), place_objects_around();
extern void put_building(), follow_map(), slUnitMatrix(), slTranslate(), slScrMatSet(), slScrMatConv(), slScale(), slRotX(), slLookR();
extern void slLoadMatrix(), slGetMatrix(), slDispCenterR(), slCurRpara(), sl16MapRA();

s16 get_ceiling_height(s16 x, s16 z)
{
    s16 height;

    if (!room) {
        x -= 0x1000;
        z -= 0x1000;
        x = (x & 0xC00) >> 10;
        z = (z & 0xC00) >> 8;
        height = ceiling_heights[z | x] * 16;
    } else
        height = 512;
    return height;
}

s32 get_ceiling_height_at(Vector *position)
{
    return (s16)get_ceiling_height(position->x >> 16, position->z >> 16);
}

s32 get_ground_type(Vector *position)
{
    s8 *types = (s8 *) 0x26C000;
    u32 x, z;

    x = position->x >> 22;
    x &= 0xFF;
    z = (-position->z >> 15) & 0x7F80;
    x -= 64;
    if (x <= 128) {
        z -= 0x2000;
        if (z <= 0x4000)
            return types[z | x];
    }
    return 0;
}

s32 check_off_map_or_solid(s32 *position)
{
    s32 map;

    if (!check_off_map(position))
        map = check_map(position);
    else
        map = 1;
    return map;
}

void load_map_square(u16 column, u16 row, s32 to_column, s32 to_row)
{
    s16 *heights;
    s16 *line;
    s16 *height;
    s32 x, z, square;

    to_column &= 7;
    to_row &= 7;
    heights = height_map + ((to_column << 5) + (to_row << 13));
    line = heights - 256;
    for (z = 0; z < 32; z++) {
        height = (line += 256);
        for (x = 0; x < 32; x++)
            *(height++) = 0;
    }
    column -= 8;
    row -= 8;
    if ((u32)(column | row) <= 16) {
        square = (column & 15) + (~row & 15) * 16;
        if (!data_060612B0[data_0605E668[square].number]) {
            row = data_0605E668[square].count;
            while (row--)
                put_building(heights, &data_0605E668[square].buildings[row]);
        }
    }
}

void load_map_around(void)
{
    s16 unused[6] = {-512, -512, -512, -512, -512, -512};
    s32 i, j, column, to_column;

    follow_map();
    data_060613F6 = (player.position.x >> 25) & 31;
    data_0606397A = (player.position.z >> 25) & 31;
    data_06061428 = (data_060613FA = data_060613F6 - 3);
    data_060628A4 = (data_060613BC = data_0606397A - 3);
    for (i = 0; i < 7; i++) {
        column = data_06061428;
        to_column = data_060613FA;
        for (j = 0; j < 7; j++)
            load_map_square(column++ & 31, data_060628A4 & 31, to_column++ & 7, data_060613BC & 7);
        data_060628A4++;
        data_060613BC++;
    }
    if (player.position.x & 0x1000000) {
        i = 4;
        column = -1;
    } else {
        i = -4;
        column = 1;
    }
    data_06061428 = (data_060612A0 = data_060613F6 + i);
    if (player.position.z & 0x1000000) {
        i = 4;
        to_column = -1;
    } else {
        i = -4;
        to_column = 1;
    }
    data_060628A4 = (data_060639AC = data_0606397A + i);
    for (i = 0; i < 8; i++) {
        load_map_square(data_06061428 & 31, data_060628A4 & 31, data_06061428 & 7, data_060628A4 & 7);
        load_map_square(data_060612A0 & 31, data_060639AC & 31, data_060612A0 & 7, data_060639AC & 7);
        data_06061428 += column;
        data_060639AC += to_column;
    }
    data_060613F6 = (data_0606397A = 0);
    data_060613FA = (data_060612AC = (data_060613BC = (data_060613FE = 0)));
    data_06061428 = (data_060612A0 = (data_060628A4 = (data_060639AC = 0)));
    data_06061532 = (data_06063B32 = 0);
    highest_y = -512;
    data_06062930 = 0;
}

void init_map(void)
{
    u32 *list = (u32 *) 0x23D000;
    u32 *model;
    s32 *points;
    u32 value;
    s32 v, x, y, z;
    u16 i, j, number, first, square;

    for (i = 0; i < 256; i++) {
        value = *(list++);
        if (value - 0x23D000 > 0x1C000 || value & 3)
            break;
        model = (u32 *)value;
        value = *(model++);
        if (value - 0x23D000 > 0x1C000 || value & 3)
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
        data_06063B40[i].width = (x >> 16) + 64;
        data_06063B40[i].height = y >> 17;
        data_06063B40[i].depth = (z >> 16) + 64;
    }
    z = 0x2E00;
    first = 240;
    square = 0;
    for (i = 0; i < 16; i++) {
        x = 0x1000;
        number = first;
        for (j = 0; j < 16; j++) {
            data_0605E668[square].x = x;
            data_0605E668[square].z = z;
            data_0605E668[square].number = number;
            square++;
            number++;
            x += 512;
        }
        z -= 512;
        first -= 16;
    }
    i = 0;
    load_map_around();
    data_060613F2 = (data_060628A2 = 0);
    data_060613FC = (data_0605F190 = 0);
    data_060628A0 = (data_06063B38 = 0);
    data_06061424 = (data_06061406 = 0);
    data_06063B36 = (data_06061402 = 0);
    data_0606140C = (data_060613F4 = 0);
    data_06061532 = (data_06063B32 = 0);
    for (j = 0; j < 256; j++)
        data_060612B0[j] = i;
}

void draw_ground(Matrix *matrix, s32 whole)
{
    Vector horizon, screen;

    slCurRpara(0);
    slLoadMatrix(data_060613C0);
    slScrMatSet();
    slLoadMatrix(view_matrix);
    if (whole) {
        slTranslate(0x10000000, 0, 0x30000000);
        slScale(0x40000, 0x10000, 0x40000);
        slRotX(-0x4000);
    } else {
        slUnitMatrix(0);
        slTranslate(0, 0, -0x80000);
    }
    slScrMatConv();
    slGetMatrix(data_060613C0);
    slCurRpara(1);
    slLookR(0, 0);
    slDispCenterR(data_0606152C, data_0606397C);
    slLoadMatrix(matrix);
    horizon.y = 0;
    horizon.z = 0;
    horizon.x = 0x40000000;
    slConvert3Dto2D(&horizon, &screen);
    screen.y += 114;
    if (screen.y > 512)
        screen.y = 512;
    data_0606152C = cameras[data_0606E88C].yaw * 2048 + data_06061414;
    data_0606397C = screen.y * 0x10000 + data_060639E8;
    if (object_destroyed[0])
        data_060639E8 -= 0x80000;
}

void room_task(void)
{
    u8 pictures[6][16] = {{128, 129, 132, 133, 130, 131, 134, 135, 144, 144, 144, 144, 144, 144, 144, 144}, {144, 144, 144, 144, 144, 144, 144, 144, 136, 144, 144, 144, 144, 144, 144, 144}, {144, 144, 144, 144, 144, 144, 144, 144, 144, 137, 144, 144, 144, 144, 144, 144}, {144, 144, 144, 144, 144, 144, 144, 144, 144, 144, 140, 144, 144, 144, 144, 144}, {144, 144, 144, 144, 144, 144, 144, 144, 144, 144, 144, 141, 144, 144, 144, 144}, {144, 144, 144, 144, 144, 144, 144, 144, 144, 144, 144, 144, 138, 139, 142, 143}};
    u8 rooms[16] = {5, 5, 5, 5, 1, 2, 3, 4, 0, 0, 0, 0, 0, 0, 0, 0};
    s16 distances[6][2] = {{896, 2}, {1408, 4}, {1408, 4}, {1408, 4}, {1408, 4}, {1152, 3}};
    u16 x, z, square;
    u8 hidden;

    if (room == room_shown)
        return;
    for (z = 0; z < 16; z++) {
        for (x = 0; x < 4; x++) {
            if (room == rooms[(z & 12) + x])
                hidden = 0;
            else
                hidden = 1;
            square = z * 16 + x * 4;
            data_060612B0[square++] = hidden;
            data_060612B0[square++] = hidden;
            data_060612B0[square++] = hidden;
            data_060612B0[square++] = hidden;
        }
    }
    view_distance = distances[room][0];
    data_0606292E = distances[room][1];
    load_map_around();
    sl16MapRA(pictures[room]);
    room_shown = room;
    place_objects_around();
    if (room == 3)
        start_color_fade(1, 1904, 6000, 16, 0, 0);
    else
        start_color_fade(0, 6000, 6000, 16, 0, 0);
}
