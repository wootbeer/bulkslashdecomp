/* Map */
#include "stage.h"

typedef struct { s32 heights; s8 x, z, width, depth; } Shape;
extern struct { s16 width, height, depth; } building_sizes[];
extern s16 default_ground_type, stage, highest_y, map_column_to_z, map_shift_x, map_square_x, map_column_to_x, map_row_left, map_shift_z;
extern s16 map_square_z, map_column_left, lowest_y, room, map_unused_1, map_unused_3, map_unused_2, map_unused_5, map_unused_7, map_unused_4;
extern s16 map_unused_8, map_unused_9, map_unused_6, map_unused_10, view_distance, far_fade_distance, room_shown;
extern s32 map_middle_z, map_middle_x, map_before_z, map_before_x, sky_move_x, sky_x, sky_y, sky_move_y;
extern u8 building_hidden[], ground_matrix[];
extern MapSquare *map_parts;
extern Player player;
extern u16 map_row_x, map_row_to_x, map_row_to_z, map_column_x, map_column_z, map_row_z, camera;
extern Camera cameras[4];
extern Matrix view_matrix;
extern s32 slAtan(), slSquart(), slConvert3Dto2D(), slCos(), slMulFX(), place_objects_around();
extern void slLoadMatrix(), slTranslate(), slCurRpara(), slDispCenterR(), slGetMatrix(), slGetTranslate(), slLoadTranslate(), slLookR(), slRotX();
extern void slScale(), slScrMatConv(), slScrMatSet(), slUnitMatrix(), sl16MapRA();

s32 push_from_corner(position, corner, slope, end_point)
    Vector *position;
    Vector *corner;
    s16 *slope;
    Vector *end_point;
{
    struct 
{ s32 x; s32 y; } d;
    struct 
{ s32 x; s32 y; } e;
    s32 t, result;

    d.x = slope[0] * 0x10000 + corner->x - position->x;
    d.y = slope[1] * 0x10000 + corner->y - position->y;
    t = -(d.x * slope[2] + d.y * slope[3]) >> 1;
    e.x = t * slope[2] + d.x;
    e.y = t * slope[3] + d.y;
    if (((e.x < 0) ? (-e.x) : (e.x)) <= 0xB404F) {
        t = 0;
        if (slope[2] >= 0) {
            if (d.x > e.x)
                t = 1;
            if (slope[2] * 0x100000 + d.x < e.x)
                t = -1;
        } else {
            if (d.x < e.x)
                t = 1;
            if (slope[2] * 0x100000 + d.x > e.x)
                t = -1;
        }
        if (!t) {
            position->x += slope[3] * 0xB404F + e.x;
            position->y += e.y - slope[2] * 0xB404F;
        } else if (t > 0) {
            end_point->x = d.x;
            end_point->y = d.y;
        } else {
            end_point->x = slope[2] * 0x100000 + d.x;
            end_point->y = slope[3] * 0x100000 + d.y;
        }
        result = (t) ? (-1) : (1);
    } else
        result = 0;
    return result;
}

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
    return default_ground_type;
}

s32 check_off_map(position)
    Vector *position;
{
    s32 result;

    if ((u32)(position->x - map_middle_x + 0x6000000) > 0xBFFFFFF)
        result = 1;
    else
        result = 0;
    if ((u32)(position->z - map_middle_z + 0x6000000) > 0xBFFFFFF)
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

void put_building(s16 *to, PlacedBuilding *placed)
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

void load_map_square(u16 column, u16 row2, s32 column_to, s32 row_to)
{
    s16 *squares;
    s16 *to;
    s16 *row;
    s32 i, j, at;
    u16 count;

    column_to &= 7;
    row_to &= 7;
    squares = height_map + ((column_to << 5) + (row_to << 13));
    row = squares - 256;
    for (i = 0; i < 32; i++) {
        to = (row += 256);
        for (j = 0; j < 32; j++)
            *(to++) = 0;
    }
    column -= 8;
    row2 -= 8;
    if ((column | row2) <= 16) {
        at = (column & 15) + (~row2 & 15) * 16;
        if ((stage == 2 || stage == 3 || stage == 4 || stage == 6) && building_hidden[(s16)map_parts[at].number])
            return;
        row2 = map_parts[at].count;
        while (row2--)
            put_building(squares, &map_parts[at].buildings[row2]);
    }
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

void follow_map(void)
{
    s32 x, z, moved, d, near;
    s16 value, value2;

    moved = 0;
    x = player.position.x & 0x3E000000;
    z = (near = player.position.z & 0x3E000000);
    d = x - map_before_x;
    if (d) {
        map_before_x = x;
        map_shift_x = (!(d & 0x4000000)) ? (map_shift_x + 1) : (map_shift_x - 1);
    }
    near -= map_before_z;
    if (near) {
        map_before_z = z;
        map_shift_z = (!(near & 0x4000000)) ? (map_shift_z + 1) : (map_shift_z - 1);
    }
    if (map_shift_x > 7)
        map_shift_x -= 8;
    else if (map_shift_x < 0)
        map_shift_x += 8;
    if (map_shift_z > 7)
        map_shift_z -= 8;
    else if (map_shift_z < 0)
        map_shift_z += 8;
    map_square_x = x >> 25;
    map_square_z = z >> 25;
    near = (player.position.x + 0x1000000) & 0x3E000000;
    d = near - map_middle_x;
    if (d)
        map_middle_x = near;
    moved |= d;
    near = (player.position.z + 0x1000000) & 0x3E000000;
    d = near - map_middle_z;
    if (d)
        map_middle_z = near;
    if (d | moved) {
        value = (player.position.x & 0x1000000) ? (4) : (-4);
        value2 = (player.position.z & 0x1000000) ? (4) : (-4);
        map_column_to_x = (map_row_to_x = (value + map_square_x) & 7);
        map_column_to_z = (map_row_to_z = (value2 + map_square_z) & 7);
        map_column_x = (map_row_x = ((x >> 25) + value) & 31);
        map_column_z = (map_row_z = ((z >> 25) + value2) & 31);
        map_row_left = (value2 > 0) ? (-8) : (8);
        map_column_left = (value <= 0) ? (8) : (-8);
    }
}

void follow_map_task(void)
{
    if (map_row_left) {
        load_map_square(map_column_x, map_column_z, map_column_to_x, map_column_to_z);
        if (map_row_left > 0) {
            map_column_z = (map_column_z + 1) & 31;
            map_column_to_z = (map_column_to_z + 1) & 7;
            map_row_left--;
        } else {
            map_column_z = (map_column_z - 1) & 31;
            map_column_to_z = (map_column_to_z - 1) & 7;
            map_row_left++;
        }
    }
    if (map_column_left) {
        load_map_square(map_row_x, map_row_z, *((s16 *)(&map_row_to_x)), *((s16 *)(&map_row_to_z)));
        if (map_column_left > 0) {
            map_row_x = (map_row_x + 1) & 31;
            *((s16 *)(&map_row_to_x)) = (*((s16 *)(&map_row_to_x)) + 1) & 7;
            map_column_left--;
        } else {
            map_row_x = (map_row_x - 1) & 31;
            *((s16 *)(&map_row_to_x)) = (*((s16 *)(&map_row_to_x)) - 1) & 7;
            map_column_left++;
        }
    }
}

void load_map_around(void)
{
    s16 value2[12] = {-192, -192, -256, -384, -256, -512, -512, -512, -512, -512, -512, -512};
    s32 i, value, map_column_to_x_now, j;

    follow_map();
    map_square_x = (player.position.x >> 25) & 31;
    map_square_z = (player.position.z >> 25) & 31;
    *((s16 *)(&map_column_x)) = (map_column_to_x = map_square_x - 3);
    *((s16 *)(&map_column_z)) = (map_column_to_z = map_square_z - 3);
    for (i = 0; i <= 6; i++) {
        value = *((s16 *)(&map_column_x));
        map_column_to_x_now = map_column_to_x;
        for (j = 0; j <= 6; j++)
            load_map_square(value++ & 31, *((s16 *)(&map_column_z)) & 31, map_column_to_x_now++ & 7, map_column_to_z & 7);
        (*((s16 *)(&map_column_z)))++;
        map_column_to_z++;
    }
    if (player.position.x & 0x1000000) {
        i = 4;
        value = -1;
    } else {
        i = -4;
        value = 1;
    }
    *((s16 *)(&map_column_x)) = (*((s16 *)(&map_row_x)) = map_square_x + i);
    if (player.position.z & 0x1000000) {
        i = 4;
        map_column_to_x_now = -1;
    } else {
        i = -4;
        map_column_to_x_now = 1;
    }
    *((s16 *)(&map_column_z)) = (*((s16 *)(&map_row_z)) = map_square_z + i);
    for (i = 0; i <= 7; i++) {
        load_map_square(*((s16 *)(&map_column_x)) & 31, *((s16 *)(&map_column_z)) & 31, *((s16 *)(&map_column_x)) & 7, *((s16 *)(&map_column_z)) & 7);
        load_map_square(*((s16 *)(&map_row_x)) & 31, *((s16 *)(&map_row_z)) & 31, *((s16 *)(&map_row_x)) & 7, *((s16 *)(&map_row_z)) & 7);
        *((s16 *)(&map_column_x)) += value;
        *((s16 *)(&map_row_z)) += map_column_to_x_now;
    }
    map_square_x = (map_square_z = 0);
    map_row_left = (map_column_left = 0);
    map_column_to_x = (map_row_to_x = 0);
    map_column_to_z = (map_row_to_z = 0);
    *((s16 *)(&map_column_x)) = (*((s16 *)(&map_row_x)) = 0);
    map_row_left = (map_column_left = (*((s16 *)(&map_column_z)) = (*((s16 *)(&map_row_z)) = 0)));
    if (stage == 4)
        highest_y = value2[room];
    else if (stage == 3)
        highest_y = -2304;
    else
        highest_y = -2048;
    if (stage == 3)
        lowest_y = 512;
    else
        lowest_y = 0;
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
    default_ground_type = numbers[stage];
    map_shift_x = (map_shift_z = 0);
    map_unused_2 = (map_unused_1 = 0);
    map_unused_9 = (map_unused_10 = 0);
    map_unused_8 = (map_unused_7 = 0);
    map_unused_6 = (map_unused_5 = 0);
    map_unused_4 = (map_unused_3 = 0);
    map_row_left = (map_column_left = 0);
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
    slLoadMatrix(ground_matrix);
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
    slGetMatrix(ground_matrix);
    slCurRpara(1);
    slLookR(0, 0);
    slDispCenterR(sky_x, sky_y);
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
    sky_x = cameras[camera].yaw * 2048 + sky_move_x;
    if (stage != 3) {
        sky_y = place2.y * 0x10000 + sky_move_y;
        sky_move_x += 0x4000;
        if (stage == 5) {
            sky_y += 0x40000;
            sky_move_x += 0x4000;
        }
    } else
        sky_y = cameras[camera].roll * 2048 + sky_move_y - 0x500000;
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
        far_fade_distance = distances[room][1];
    }
    load_map_around();
    sl16MapRA(pictures[plan][room]);
    room_shown = room;
    place_objects_around();
}
