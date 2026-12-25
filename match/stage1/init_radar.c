/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s16 stage, highest_y;
extern Target targets[16];
typedef struct { u16 kind, strength, x, y, z, argument, number; } RadarPlaced;
typedef struct { u16 first[257]; RadarPlaced places[1]; } RadarPlacing;
extern u16 radar_colors[];

extern u16 *player_picture_colors;
extern Vector target_asked_from;
extern s32 map_hidden, big_map_shown, target_distance, target_distance_before, target_turn_wait;
extern s16 target, target_spark, target_asked, target_direction, target_direction_before;
void init_radar(void)
{
    RadarPlacing *map = (RadarPlacing *)0x06092000;
    s32 i, n = 0;
    u16 *colors, *other;

    for (i = 0; i < map->first[0]; i++) {
        if ((map->places[i].kind & 0x3FFF) == 8) {
            targets[n].on = 1;
            targets[n].number = map->places[i].argument & 255;
            targets[n].x = map->places[i].x + 0x1000 << 16;
            targets[n].z = map->places[i].z + 0x1000 << 16;
            n++;
        }
    }
    for (n = 0; n < 16; n++) {
        targets[n].map_x = 0x238;
        targets[n].map_y = 0x110;
    }
    radar_colors[2] = 0x8080;
    radar_colors[3] = 0x200;
    radar_colors[7] = 0x83FF;
    radar_colors[6] = 0xC11F;
    radar_colors[7] = 0x83FF;
    radar_colors[8] = 0xFE1F;
    radar_colors[9] = 0xFFF0;
    radar_colors[15] = 0x7FFF;
    colors = player_picture_colors;
    other = &colors[8];
    colors[10] = 0xDF00;
    *other = 64;
    colors[9] = 64;
    colors[11] = 0x840;
    big_map_shown = 0;
    map_hidden = 0;
    target_asked_from.x = target_asked_from.y = target_asked_from.z = 0;
    target = target_spark = -1;
    target_asked = 0;
    target_direction = target_direction_before = 0;
    target_distance = target_distance_before = target_turn_wait = 0;
}



