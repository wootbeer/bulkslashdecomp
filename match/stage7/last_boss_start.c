/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct { s16 parent, model; s16 x, y, z; s16 turn_order; ANGLE angle_x, angle_y, angle_z; s16 middle_x, middle_y, middle_z; s16 shape, radius, height; s16 kind; } BossPart;
extern Object objects[];
extern Camera cameras[];
extern Target targets[16];
extern s16 no_disc, camera_wanted, second_battle, section_loading, sound_map_change[];
extern s8 object_destroyed[];
extern s32 stop_stage_fades();
extern s32 start_color_fade();
extern s32 start_color_offset_fade();
extern s32 sound_change_map_start();
extern s32 sound_change_map_end();
extern s32 section_load_later();
void last_boss_start(s8 object)
{
    BossPart parts[25] = {
        { 0, 112, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 96, 0, 0 },
        { 0, 113, 0, 0, 60, 15, 0, 0, 0, 0, 0, 0, -1, 256, 0, 0 },
        { 0, 114, 0, 0, -60, 15, 0, 0, 0, 0, 0, 0, -1, 256, 0, 0 },
        { 0, 115, 30, 30, 20, 0, 0, 0, 0, 0, 0, 0, -1, 256, 0, 0 },
        { 0, 116, 30, 30, -20, 0, 0, 0, 0, 0, 0, 0, -1, 256, 0, 0 },
        { 0, 117, 58, 12, 0, 15, 0, 0, 0, 0, 0, 0, -1, 256, 0, 0 },
        { 0, 118, 15, -5, 0, 15, 0, 0, 0, 0, 0, 0, -1, 256, 0, 0 },
        { 0, 121, 3, -12, 17, 15, 0, 0, 0, 0, 10, 0, -1, 256, 0, 3 },
        { 7, 121, 0, 0, 0, 7, 0, 0, 0, 0, 10, 0, -1, 256, 0, 3 },
        { 8, 121, 0, 0, 0, 7, 0, 0, 0, 0, 10, 0, -1, 256, 0, 3 },
        { 9, 121, 0, 0, 0, 7, 0, 0, 0, 0, 10, 0, -1, 256, 0, 3 },
        { 10, 119, 8, 0, 0, 7, 0, -0x8000, 0, 0, 10, 0, -1, 256, 0, 2 },
        { 0, 121, 3, -12, -17, 7, 0, 0, 0, 0, 10, 0, -1, 256, 0, 3 },
        { 12, 121, 0, 0, 0, 7, 0, 0, 0, 0, 10, 0, -1, 256, 0, 3 },
        { 13, 121, 0, 0, 0, 7, 0, 0, 0, 0, 10, 0, -1, 256, 0, 3 },
        { 14, 121, 0, 0, 0, 7, 0, 0, 0, 0, 10, 0, -1, 256, 0, 3 },
        { 15, 119, 8, 0, 0, 7, 0, -0x8000, 0, 0, 0, 0, -1, 256, 0, 2 },
        { 11, 120, 3, 5, 0, 3, 0, 0, 0, 0, 0, 0, -1, 256, 0, 0 },
        { 16, 120, 3, 5, 0, 3, 0, 0, 0, 0, 0, 0, -1, 256, 0, 0 },
        { 0, 122, -23, 0, 24, 15, 0, 0, 0, 0, 0, 0, -1, 256, 0, 0 },
        { 19, 123, 0, -77, 50, 15, 0, 0, 0, 0, 0, 0, -1, 256, 0, 0 },
        { 19, 124, 0, 0, 91, 15, 0, 0, 0, 0, 0, 0, -1, 256, 0, 1 },
        { 0, 122, -23, 0, -24, 15, 0, -0x8000, 0, 0, 0, 0, -1, 256, 0, 0 },
        { 22, 123, 0, -77, 50, 15, 0, 0, 0, 0, 0, 0, -1, 256, 0, 0 },
        { 22, 124, 0, 0, 91, 15, 0, 0, 0, 0, 0, 0, -1, 256, 0, 1 }
    };
    Vector colors[2] = { { -255, -255, -255 }, { 0, 0, 0 } };
    Vector unused;
    s16 part, i, guns;

    if (!no_disc) {
        if (!objects[object].work[0]) {
            camera_wanted = 1;
            cameras[1].position.x = cameras[0].position.x;
            cameras[1].position.y = cameras[0].position.y;
            cameras[1].position.z = cameras[0].position.z;
            cameras[1].yaw = cameras[0].yaw;
            cameras[1].roll = cameras[0].roll;
            cameras[1].distance = cameras[0].distance;
            cameras[1].height = cameras[0].height;
            second_battle = 1;
            if (!section_load_later(7))
                objects[object].work[0] = 1;
            return;
        }
        if (section_loading)
            return;
        if (sound_map_change[0] < 0)
            return;
        switch (objects[object].work[0]) {
        case 1:
            sound_change_map_start(9, 0);
            objects[object].work[0]++;
            return;
        case 2:
            if (!section_load_later(8))
                objects[object].work[0]++;
            return;
        case 3:
            sound_change_map_end();
            break;
        }
    }
    stop_stage_fades();
    start_color_fade(1, 3328, 0x1400, 256, 0, 0);
    start_color_offset_fade(0, 83, 8, &colors[0], &colors[1]);
    camera_wanted = 0;
    objects[object].flags |= -0x7EA0;
    part = object;
    i = guns = 0;
    while (part >= 0) {
        objects[part].flags |= 112;
        if (parts[i].shape >= 0) {
            objects[part].shape = parts[i].shape;
            objects[part].radius = parts[i].radius;
            objects[part].height = parts[i].height;
            objects[part].life = -1;
        } else {
            objects[part].shape = 0;
            objects[part].radius = parts[i].radius;
            objects[part].height = parts[i].height;
            objects[part].life = 0;
        }
        objects[part].angle.x = parts[i].angle_x;
        objects[part].angle.y = parts[i].angle_y;
        objects[part].angle.z = parts[i].angle_z;
        objects[part].middle.x = parts[i].middle_x;
        objects[part].middle.y = parts[i].middle_y;
        objects[part].middle.z = parts[i].middle_z;
        if (i) {
            objects[part].position.x = parts[i].x << 17;
            objects[part].position.y = parts[i].y << 17;
            objects[part].position.z = parts[i].z << 17;
        }
        objects[part].model = parts[i].model;
        objects[part].turn_order = parts[i].turn_order;
        objects[part].parent = parts[i].parent;
        objects[part].damage = 256;
        if (parts[i].kind) {
            switch (parts[i].kind) {
            case 1:
                objects[part].hidden = -1;
                objects[part].flags &= ~64;
                break;
            case 2:
                objects[part].matrix_flags |= 128;
                if (!guns)
                    objects[object].work[18] = part;
                else
                    objects[object].work[19] = part;
                guns++;
                break;
            case 3:
                objects[part].hidden = -1;
                objects[part].matrix_flags |= 128;
                break;
            }
        }
        i++;
        part = objects[part].after;
    }
    objects[object].life = 2048;
    objects[object].points = 30000;
    objects[object].position.y = -0xE00000;
    objects[object].work[0] = 0;
    objects[object].work[11] = -1;
    objects[object].work[27] = objects[object].position.y >> 16;
    objects[object].work[24] = 0;
    objects[object].work[25] = 0;
    start_color_fade(4, 0xD2E, 0x142E, 1, 0, 8);
    start_color_fade(4, 0xD3E, 0x143E, 1, 0, 8);
    start_color_fade(4, 0xD4E, 0x144E, 1, 0, 8);
    start_color_fade(5, 0x14CA, 0x14CA, 4, 0, 16);
    start_color_fade(5, 0x14E1, 0x14E1, 15, 0, 16);
    start_color_fade(0, 0x14DE, 0x14DE, 1, 0, 0);
    for (part = 0; part < 16; part++)
        targets[part].on = 0;
    object_destroyed[255] = 0;
}

