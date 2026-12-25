/* Map more */
#include "stage.h"

extern s16 view_distance, far_fade_distance, room, room_shown, stage;
extern u8 data_06034648[], data_06034588[], building_hidden[];
extern void sl16MapRA(), memcpy(), load_map_around();
extern s32 place_objects_around();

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
