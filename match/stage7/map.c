/* Map */
#include "stage.h"

typedef struct { s32 heights; s8 x, z, width, depth; } Building;
extern struct { s16 width, height, depth; } building_sizes[];
extern s16 room, ceiling_heights[], highest_y, map_unused_12, map_row_z, map_square_z, lowest_y, map_column_z, map_unused_11, map_column_x;
extern s16 map_column_to_x, map_square_x, map_column_to_z, map_row_x, map_unused_1, map_unused_3, map_unused_5, map_unused_2, map_unused_7;
extern s16 map_unused_9, map_unused_6, map_unused_10, map_unused_13, map_unused_4, map_unused_8, map_unused_14, view_distance, room_shown;
extern s16 far_fade_distance;
extern u8 building_hidden[], ground_matrix[];
extern MapSquare *map_parts;
extern u16 map_row_to_z, map_row_to_x, camera;
extern Player player;
extern Matrix view_matrix;
extern s8 object_destroyed[];
extern s32 sky_move_y, sky_y, sky_x, sky_move_x;
extern Camera cameras[4];
extern s32 check_map(), check_off_map(), slConvert3Dto2D(), start_color_fade(), place_objects_around();
extern void follow_map(), slUnitMatrix(), slTranslate(), slScrMatSet(), slScrMatConv(), slScale(), slRotX(), slLookR(), slLoadMatrix();
extern void slGetMatrix(), slDispCenterR(), slCurRpara(), sl16MapRA();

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

s32 get_ceiling_height_at(position)
    Vector *position;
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

void put_building(s16 *to, PlacedBuilding *place)
{
    u16 *heights;
    s16 *at;
    Building *buildings = (Building *) 0x260000;
    u8 number;
    s32 x, z, step, line, height;
    u16 kind;

    kind = place->kind;
    x = (u8)kind;
    number = x;
    kind &= 0xC000;
    if (buildings[number].heights >= 0) {
        heights = (u16 *)(0x260800 + buildings[number].heights);
        to += ((place->x >> 4) & 31) + ((place->z << 4) & 0x1F00);
        height = (-place->height << 4) & 0x7F00;
        switch (kind >> 14) {
        case 0:
            step = 1;
            line = 256;
            to += buildings[number].x + (buildings[number].z << 8);
            break;
        case 1:
            step = -256;
            line = 1;
            to += buildings[number].z + (~buildings[number].x << 8);
            break;
        case 2:
            step = -1;
            line = -256;
            to += ~buildings[number].x + (~buildings[number].z << 8);
            break;
        case 3:
            step = 256;
            line = -1;
            to += ~buildings[number].z + (buildings[number].x << 8);
            break;
        }
        z = buildings[number].depth - 1;
        do {
            at = to;
            x = buildings[number].width - 1;
            do {
                if ((u32)at < 0x26090000) {
                    kind = *(heights++);
                    if (kind)
                        *at = (kind + height) & 0x7FFF;
                    at += step;
                }
            } while (x-- > 0);
            to += line;
        } while (z-- > 0);
    }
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
        if (!building_hidden[map_parts[square].number]) {
            row = map_parts[square].count;
            while (row--)
                put_building(heights, &map_parts[square].buildings[row]);
        }
    }
}

void load_map_around(void)
{
    s16 unused[6] = {-512, -512, -512, -512, -512, -512};
    s32 i, j, column, to_column;

    follow_map();
    map_square_x = (player.position.x >> 25) & 31;
    map_square_z = (player.position.z >> 25) & 31;
    map_column_x = (map_column_to_x = map_square_x - 3);
    map_column_z = (map_column_to_z = map_square_z - 3);
    for (i = 0; i < 7; i++) {
        column = map_column_x;
        to_column = map_column_to_x;
        for (j = 0; j < 7; j++)
            load_map_square(column++ & 31, map_column_z & 31, to_column++ & 7, map_column_to_z & 7);
        map_column_z++;
        map_column_to_z++;
    }
    if (player.position.x & 0x1000000) {
        i = 4;
        column = -1;
    } else {
        i = -4;
        column = 1;
    }
    map_column_x = (map_row_x = map_square_x + i);
    if (player.position.z & 0x1000000) {
        i = 4;
        to_column = -1;
    } else {
        i = -4;
        to_column = 1;
    }
    map_column_z = (map_row_z = map_square_z + i);
    for (i = 0; i < 8; i++) {
        load_map_square(map_column_x & 31, map_column_z & 31, map_column_x & 7, map_column_z & 7);
        load_map_square(map_row_x & 31, map_row_z & 31, map_row_x & 7, map_row_z & 7);
        map_column_x += column;
        map_row_z += to_column;
    }
    map_square_x = (map_square_z = 0);
    map_column_to_x = (map_row_to_x = (map_column_to_z = (map_row_to_z = 0)));
    map_column_x = (map_row_x = (map_column_z = (map_row_z = 0)));
    map_unused_11 = (map_unused_12 = 0);
    highest_y = -512;
    lowest_y = 0;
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
            map_parts[square].x = x;
            map_parts[square].z = z;
            map_parts[square].number = number;
            square++;
            number++;
            x += 512;
        }
        z -= 512;
        first -= 16;
    }
    i = 0;
    load_map_around();
    map_unused_3 = (map_unused_4 = 0);
    map_unused_2 = (map_unused_1 = 0);
    map_unused_13 = (map_unused_14 = 0);
    map_unused_10 = (map_unused_9 = 0);
    map_unused_8 = (map_unused_7 = 0);
    map_unused_6 = (map_unused_5 = 0);
    map_unused_11 = (map_unused_12 = 0);
    for (j = 0; j < 256; j++)
        building_hidden[j] = i;
}

void draw_ground(Matrix *matrix, s32 whole)
{
    Vector horizon, screen;

    slCurRpara(0);
    slLoadMatrix(ground_matrix);
    slScrMatSet();
    slLoadMatrix((u8 *)(&view_matrix));
    if (whole) {
        slTranslate(0x10000000, 0, 0x30000000);
        slScale(0x40000, 0x10000, 0x40000);
        slRotX(-0x4000);
    } else {
        slUnitMatrix(0);
        slTranslate(0, 0, -0x80000);
    }
    slScrMatConv();
    slGetMatrix(ground_matrix);
    slCurRpara(1);
    slLookR(0, 0);
    slDispCenterR(sky_x, sky_y);
    slLoadMatrix(matrix);
    horizon.y = 0;
    horizon.z = 0;
    horizon.x = 0x40000000;
    slConvert3Dto2D(&horizon, &screen);
    screen.y += 114;
    if (screen.y > 512)
        screen.y = 512;
    sky_x = cameras[camera].yaw * 2048 + sky_move_x;
    sky_y = screen.y * 0x10000 + sky_move_y;
    if (object_destroyed[0])
        sky_move_y -= 0x80000;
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
            building_hidden[square++] = hidden;
            building_hidden[square++] = hidden;
            building_hidden[square++] = hidden;
            building_hidden[square++] = hidden;
        }
    }
    view_distance = distances[room][0];
    far_fade_distance = distances[room][1];
    load_map_around();
    sl16MapRA(pictures[room]);
    room_shown = room;
    place_objects_around();
    if (room == 3)
        start_color_fade(1, 1904, 6000, 16, 0, 0);
    else
        start_color_fade(0, 6000, 6000, 16, 0, 0);
}
