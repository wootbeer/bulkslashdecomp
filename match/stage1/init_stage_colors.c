/* by itself: its declarations differ from the others' */
#include "stage.h"
extern u16 camera;
extern u16 camera_wanted;
extern u8 data_060273C4[];
extern s32 data_0605C978;
extern s16 data_0605DEEE;
extern s32 data_0605EF48;
extern s16 data_0605EFB0[];
extern u16 data_06069E4E;
extern u16 data_060B5200;
extern u16 data_060B5202;
extern u8 data_060FFDC6[];
extern s16 room;
extern s16 room_shown;
extern s16 stage;
extern s16 view_distance;
extern void memcpy();
extern s32 start_color_fade();
void init_stage_colors(void){
    s16 look[7][4] = { { 28, 5649, 3080, 1024 }, { 27, 5392, 3080, 1024 }, { 24, 5136, 3080, 1024 }, { 26, 6165, 4364, 1536 }, { 31, 6679, 4878, 2048 }, { 26, 6165, 4364, 1536 }, { 24, 5136, 3080, 1024 } };
    s16 colors[7][2] = { { 0x7EB5, 0x3949 }, { 0, 0x2000 }, { 40, 74 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } };
    FIXED speeds[7][2] = { { 0x10000, 0xC0000 }, { 0x10000, 0xC0000 }, { 0x10000, 0xC0000 }, { 0, 0 }, { 0x10000, 0xC0000 }, { 0x10000, 0xC0000 }, { 0x10000, 0xC0000 } };
    s16 distances[7][2] = { { 1408, 4 }, { 1792, 5 }, { 2048, 6 }, { 1536, 4 }, { 896, 2 }, { 1792, 5 }, { 1152, 3 } };
    Vector unused;
    s16 *to;
    u16 i;

    camera = 0;
    camera_wanted = 0;
    data_06069E4E = 0;
    to = data_060FFDC6;
    for (i = 0; i < 4; i++)
        *to-- = look[stage][i];
    data_060B5200 = colors[stage][0];
    data_060B5202 = colors[stage][1];
    view_distance = distances[stage][0];
    data_0605DEEE = distances[stage][1];
    data_0605EFB0[0] = start_color_fade(4, 414, 4510, 1, 0, 16);
    data_0605EFB0[1] = start_color_fade(4, 430, 0x11AE, 1, 0, 16);
    data_0605EFB0[2] = start_color_fade(4, 366, 0x116E, 1, 0, 16);
    data_0605EFB0[3] = start_color_fade(4, 1090, 0x1442, 1, 0, 16);
    data_0605C978 = speeds[stage][0];
    data_0605EF48 = speeds[stage][1];
    room = 0;
    room_shown = -1;
}

