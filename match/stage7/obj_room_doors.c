/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct { s16 x, z, angle; } RoomDoor;
extern Object objects[];
extern Player player;
extern Camera cameras[];
extern RoomDoor room_doors[][2];
extern PlayerWarp player_warp;
extern Target targets[16];
extern s8 room_door_step, room_door_unused, object_destroyed[];
extern s16 room, camera_wanted, no_lines;
extern s32 check_far_shot();
extern s32 free_all_enemies();
extern s32 fill_map_heights();
extern s32 start_color_offset_fade();
extern s32 clear_shots();
void obj_room_doors(u8 object)
{
    s32 rooms[8] = { 0, 1, 5, 2, 3, 4, 0, 0 };
    s16 offsets[4][2] = { { 128, 0 }, { 0, -128 }, { -128, 0 }, { 0, 128 } };
    s16 areas[4][4] = { { -16, -64, 2, 8 }, { -64, -16, 8, 2 }, { -16, -64, 2, 8 }, { -64, -16, 8, 2 } };
    Vector colors[2] = { { -255, -255, -255 }, { 0, 0, 0 } };
    s16 i, n, part, quarter;
    s32 distance, x, z;

    if (objects[object].flags >= 0) {
        part = objects[object].after;
        objects[object].flags |= -0x8000;
        objects[part].flags |= 256;
        objects[part].matrix_flags |= -0x7F80;
        objects[object].turn_order = objects[part].turn_order = 2;
        objects[object].model = objects[part].model = 48;
        objects[object].hidden = objects[part].hidden = 0;
        objects[object].radius = objects[part].radius = 192;
        objects[object].step = 0;
        objects[object].work[16] = -1;
        room_door_step = 0;
        for (i = 0; i < 16; i++)
            targets[i].on = 0;
    }
    if (objects[object].work[16] != room_door_step) {
        objects[object].work[16] = room_door_step;
        i = rooms[objects[object].work[16]];
        room = i;
        part = object;
        for (n = 0; n < 2; n++) {
            objects[part].work[0] = room_doors[i][n].x;
            objects[part].work[1] = 0;
            objects[part].work[2] = room_doors[i][n].z;
            objects[part].angle.y = quarter = room_doors[i][n].angle;
            quarter = (quarter >> 14) & 3;
            distance = offsets[quarter][0];
            if (!n)
                distance >>= 1;
            objects[part].position.x = (distance + objects[part].work[0]) << 16;
            distance = offsets[quarter][1];
            if (!n)
                distance >>= 1;
            objects[part].position.z = (distance + objects[part].work[2]) << 16;
            objects[part].position.y = -0x400000;
            objects[part].work[4] = 1;
            objects[part].work[5] = 1;
            objects[part].work[6] = 0;
            part = objects[part].after;
        }
        player_warp.position.x = objects[object].work[0] << 16;
        player_warp.position.y = -0x100000;
        player_warp.position.z = objects[object].work[2] << 16;
        player_warp.angle = objects[object].angle.y - 0x4000;
        player_warp.on = 1;
        if (!objects[object].work[16])
            objects[object].position.x = objects[object].position.z = 0;
        for (i = 0; i < 16; i++)
            targets[i].on = 0;
        if (!room)
            room_door_unused = 0;
        if (objects[object].work[16])
            object_destroyed[0] = 1;
    } else {
        part = object;
        for (n = 0; n < 2; n++) {
            if (!check_far_shot(&objects[part].position)) {
                if (objects[part].work[5] == 1) {
                    quarter = (objects[part].angle.y >> 14) & 3;
                    i = 2111;
                    if (objects[part].work[4])
                        i = 63;
                    fill_map_heights(objects[part].position.x + (areas[quarter][0] << 16), objects[part].position.z + (areas[quarter][1] << 16), areas[quarter][2], areas[quarter][3], i);
                    objects[part].work[5] = 0;
                }
            } else if (!objects[part].work[5])
                objects[part].work[5] = 1;
            part = objects[part].after;
        }
        part = objects[object].after;
        if (!objects[object].step) {
            if (object_destroyed[0] != objects[part].work[4]) {
                objects[part].work[4] = object_destroyed[0];
                objects[part].work[5] = 1;
            }
            if (!object_destroyed[0]) {
                objects[part].position.y -= 0x100000;
                if (objects[part].position.y < -0xC00000)
                    objects[part].position.y = -0xC00000;
            }
            x = player.position.x >> 16;
            z = player.position.z >> 16;
            if (!object_destroyed[0] && abs(x - objects[part].work[0]) < 80 && abs(z - objects[part].work[2]) < 80) {
                objects[object].step++;
                objects[object].age = -1;
            }
        } else {
            quarter = 1;
            if (!objects[object].age) {
                camera_wanted = quarter;
                start_color_offset_fade(0, 83, 8, &colors[1], &colors[0]);
                no_lines = 1;
                free_all_enemies();
                clear_shots();
            }
            if (objects[object].age < 35) {
                objects[part].position.y += 0x100000;
                if (objects[part].position.y > -0x400000)
                    objects[part].position.y = -0x400000;
                if (objects[object].age == 34)
                    room_door_step++;
            }
            if (objects[object].age == 40) {
                if (room != 3) {
                    start_color_offset_fade(0, 83, 8, &colors[0], &colors[1]);
                    camera_wanted = 0;
                }
                objects[object].step = 0;
                no_lines = 0;
            }
            cameras[quarter].position.x = cameras[0].position.x;
            cameras[quarter].position.y = cameras[0].position.y;
            cameras[quarter].position.z = cameras[0].position.z;
            cameras[quarter].yaw = cameras[0].yaw;
            cameras[quarter].roll = cameras[0].roll;
            cameras[quarter].distance = cameras[0].distance;
            cameras[quarter].height = cameras[0].height;
        }
        if (objects[part].position.y <= -0xC00000)
            objects[part].hidden = 1;
        else
            objects[part].hidden = 0;
    }
}

