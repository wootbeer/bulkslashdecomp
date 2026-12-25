/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Matrix view_matrix;
extern s32 slPushMatrix(), slPopMatrix(), slCheckOnScreen(), slPutPolygonS(), slPutSprite();
extern void slTranslate();
extern void slRotY();
extern void slLoadMatrix();
extern Camera cameras[4];
extern MapPart *map_parts;
extern u8 building_hidden[];
extern Size building_sizes[];
extern u16 camera;
extern s16 second_battle, stage, view_distance;
#define ABS(x) ((x) >= 0 ? (x) : -(x))
#define MODELS ((s32 *)0x23D000)
void draw_map(void)
{
    s16 seen[9][9] = {
        { 0x7C, 0xFE, 0xFE, 0x7C, 0x38, 0x38, 0, 0, 0 },
        { 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0, 0, 0 },
        { 0, 6, 0xF, 0x3F, 0x3F, 0x3F, 0xF, 0x60, 0 },
        { 0, 0, 0, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F },
        { 0, 0, 0, 0x38, 0x38, 0x7C, 0xFE, 0xFE, 0x7C },
        { 0, 0, 0, 0x1F8, 0x1F8, 0x1F8, 0x1F8, 0x1F8, 0x1F8 },
        { 0, 0xC0, 0x1E0, 0x1F8, 0x1F8, 0x1F8, 0x1E0, 0xC0, 0 },
        { 0x1F8, 0x1F8, 0x1F8, 0x1F8, 0x1F8, 0x1F8, 0, 0, 0 },
        { 0, 0x7C, 0xFE, 0xFE, 0xFE, 0xFE, 0xFE, 0x7C, 0 }
    };
    Matrix unused;
    Vector at;
    Vector eye;
    s16 turn[2];
    s16 *line;
    s16 bits;
    s32 distance;
    u32 column, x, row, z;
    s32 i, j, part, size, k, high, on, lift;
    u16 kind;

    slPushMatrix();
    eye.x = cameras[camera].position.x;
    eye.y = cameras[camera].position.y;
    eye.z = cameras[camera].position.z;
    turn[0] = 0x4000 - cameras[camera].yaw;
    turn[1] = cameras[camera].roll;
    part = (u16)(turn[0] + 0x1000) >> 13;
    line = &seen[part][8];
    if (!second_battle)
        distance = view_distance << 16;
    else
        distance = 0x5800000;
    column = (eye.x >> 16) - 0x1000 >> 9;
    row = (eye.z >> 16) - 0x1000 >> 9;
    column -= 4;
    row -= 4;
    slLoadMatrix(&view_matrix);
    for (i = 0; i < 9; i++) {
        x = column;
        z = row;
        bits = *line << 6;
        line--;
        for (j = 0; j < 9; j++) {
            bits <<= 1;
            if (bits < 0 && x < 16 && z < 16) {
                part = (15 - z) * 16 + x;
                for (k = 0; k < (u16)map_parts[part].count; k++) {
                    at.x = map_parts[part].x + map_parts[part].buildings[k].x << 16;
                    at.y = map_parts[part].buildings[k].y << 16;
                    at.z = map_parts[part].z + map_parts[part].buildings[k].z << 16;
                    kind = map_parts[part].buildings[k].number & 255;
                    if (MODELS[kind] > 0) {
                        size = building_sizes[kind].width;
                        if (size < building_sizes[kind].depth)
                            size = building_sizes[kind].depth;
                        high = abs(building_sizes[kind].height) + 64;
                        if (high < size)
                            high = size;
                        high += high >> 1;
                        lift = building_sizes[kind].height << 16;
                        at.y += lift;
                        on = slCheckOnScreen(&at, high << 16);
                        at.y -= lift;
                        if (i >= 3 && i <= 5 && j >= 3 && j <= 5 && !camera)
                            if (abs(at.x - eye.x) < building_sizes[kind].width << 16 && abs(at.z - eye.z) < building_sizes[kind].depth << 16)
                                on = 0x1000000;
                        if (on > 0 && on < (size << 16) + distance) {
                            slTranslate(at.x, at.y, at.z);
                            slRotY(map_parts[part].buildings[k].number & -256);
                            if (building_hidden[map_parts[part].unknown_02])
                                switch (stage) {
                                case 0:
                                case 1:
                                case 5:
                                    slPutPolygonS(MODELS[kind]);
                                    break;
                                case 2:
                                case 3:
                                case 4:
                                case 6:
                                    break;
                                }
                            else
                                slPutPolygonS(MODELS[kind]);
                            slLoadMatrix(&view_matrix);
                        }
                    }
                }
            }
            x++;
        }
        row++;
    }
    slPopMatrix();
}



