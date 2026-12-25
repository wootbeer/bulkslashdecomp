/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 start_color_offset_fade();
extern void slTranslate();
extern s32 slPushUnitMatrix();
extern s32 slPopMatrix();
extern s32 slCalcPoint();
extern s32 rotate_matrix();
extern s32 free_all_enemies();
extern void draw_floor_number();
extern s32 clear_shots();
extern s16 stage_result;
extern s16 room;
extern s16 no_lines;
extern u16 camera;
extern Target targets[16];
extern Player player;
extern Object objects[112];
extern Camera cameras[4];
typedef struct { u16 x, z; s16 to_room, to_elevator; ANGLE angle; } Elevator;
extern Elevator elevators[7][2];
extern PlayerWarp player_warp;
void obj_elevator(u8 object)
{
    Vector black = { -255, -255, -255 };
    Vector normal = { 0, 0, 0 };
    s16 i, value, view;
    s32 x, z, distance;

    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x8000;
        objects[object].turn_order = 2;
        objects[object].model = 79;
        objects[object].hidden = 1;
        objects[object].radius = 192;
        objects[object].height = 0;
        objects[object].offset.y = 0x400000;
        objects[object].work[26] = 96;
        objects[object].work[27] = 64;
        objects[object].work[28] = 0;
        objects[object].step = 0;
        objects[object].work[0] = 1;
        objects[object].work[16] = 0;
        objects[object].work[17] = 0;
        objects[object].work[30] = -1;
        objects[object].work[31] = 16;
        objects[object].number = 0;
    } else {
        if (!objects[object].step) {
            value = objects[object].work[0] ? 128 : 64;
            x = player.position.x >> 16;
            z = player.position.z >> 16;
            for (i = 0; i < 2; i++) {
                distance = x - elevators[room][i].x;
                if (distance < 0)
                    distance = -distance;
                if (distance < value) {
                    distance = z - elevators[room][i].z;
                    if (distance < 0)
                        distance = -distance;
                    if (distance < value)
                        break;
                }
            }
            if (objects[object].work[0]) {
                if (i > 1)
                    objects[object].work[0] = 0;
            } else if ((room || i) && i < 2) {
                objects[object].work[0] = 1;
                objects[object].step = 1;
                objects[object].age = 0;
                objects[object].work[24] = elevators[room][i].x;
                objects[object].work[25] = elevators[room][i].z;
                objects[object].angle.y = elevators[room][i].angle - 0x4000;
                objects[object].work[27] = -128;
                objects[object].work[8] = 16;
                objects[object].work[16] = elevators[room][i].to_room;
                objects[object].work[17] = elevators[room][i].to_elevator;
            }
        } else {
            view = 1;
            if (objects[object].age == 1) {
                camera = view;
                start_color_offset_fade(0, 83, 8, &normal, &black);
                objects[object].hidden = 0;
                no_lines = 1;
            } else if (objects[object].age == 34) {
                value = objects[object].flags;
                free_all_enemies();
                objects[object].flags = value;
                clear_shots();
                start_color_offset_fade(0, 83, 8, &black, &normal);
                value = objects[object].work[16];
                i = objects[object].work[17];
                player_warp.position.x = elevators[value][i].x << 16;
                player_warp.position.y = -0x100000;
                player_warp.position.z = elevators[value][i].z << 16;
                player_warp.angle = elevators[value][i].angle;
                player_warp.on = 1;
                objects[object].work[24] = elevators[value][i].x;
                objects[object].work[25] = elevators[value][i].z;
                objects[object].angle.y = elevators[value][i].angle - 0x4000;
                room = value;
                for (value = 0; value < 16; value++)
                    targets[value].on = 0;
            } else if (objects[object].age == 56)
                objects[object].work[8] = -16;
            else if (objects[object].age == 68) {
                camera = 0;
                objects[object].hidden = 1;
                objects[object].step = 0;
                no_lines = 0;
                objects[object].work[30] = 1;
                objects[object].work[31] = 0;
            }
            if (objects[object].work[8]) {
                objects[object].work[27] += objects[object].work[8];
                if (objects[object].work[8] > 0) {
                    if (objects[object].work[27] >= 0)
                        objects[object].work[8] = 0;
                } else if (objects[object].work[27] <= -128)
                    objects[object].work[8] = 0;
            }
            slPushUnitMatrix();
            slTranslate(objects[object].work[24] << 16, -0x400000, objects[object].work[25] << 16);
            rotate_matrix(objects[object].turn_order, &objects[object].angle);
            slCalcPoint(objects[object].work[26] << 16, objects[object].work[27] << 16, objects[object].work[28] << 16, &objects[object].position);
            slPopMatrix();
            cameras[view].position.x = cameras[0].position.x;
            cameras[view].position.y = cameras[0].position.y;
            cameras[view].position.z = cameras[0].position.z;
            cameras[view].yaw = cameras[0].yaw;
            cameras[view].roll = cameras[0].roll;
            cameras[view].distance = cameras[0].distance;
            cameras[view].height = cameras[0].height;
        }
        if (objects[object].work[30]) {
            if (objects[object].work[30] > 0) {
                if (stage_result || objects[object].work[31] > 48) {
                    draw_floor_number(-1);
                    objects[object].work[30] = 0;
                } else {
                    draw_floor_number(objects[object].work[31]);
                    objects[object].work[31]++;
                }
            } else {
                objects[object].work[31]--;
                if (objects[object].work[31] <= 0) {
                    objects[object].work[30] = 1;
                    objects[object].work[31] = 0;
                }
            }
        }
    }
}


