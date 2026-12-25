/* Base */
#include "stage.h"

extern s32 angles_between(), clear_shots(), free_objects_from_kind(), kill_all_objects(), load_map_around(), new_object(), slMulFX(), slRandom();
extern Camera cameras[4];
extern Object objects[112];
extern u8 data_06048738[], building_hidden[];
extern u16 camera;
extern s16 message_wanted, no_lines, no_new_objects;
extern s32 slRandom();
extern void memcpy();

void base_explodes_camera(s8 object, s16 step)
{
    if (step < 0)
        switch (step & 0x7FFF) {
        case 0:
            cameras[2].distance = 0x6000000;
            cameras[2].height = 0;
            objects[object].work[3] = 0;
            break;
        case 1:
            cameras[2].distance = 0x4000000;
            cameras[2].height = 0;
            objects[object].work[3] = 0;
            break;
        case 2:
        case 3:
            cameras[2].distance = ((slRandom() & 255) << 16) + 0x4000000;
            cameras[2].height = 0;
            if (slRandom() <= 0x7FFF)
                objects[object].work[3] = -64;
            else
                objects[object].work[3] = 64;
            break;
        }
    else
        switch (step) {
        case 0:
            cameras[2].distance -= objects[object].work[3] << 16;
            if (objects[object].work[3] <= 31)
                objects[object].work[3] += 2;
            break;
        case 1:
            cameras[2].distance += objects[object].work[3] << 16;
            if (objects[object].work[3] <= 15)
                objects[object].work[3] += 2;
            break;
        case 2:
            cameras[2].yaw += objects[object].work[3];
            if (objects[object].work[3] < 0) {
                if (objects[object].work[3] > -512)
                    objects[object].work[3] -= 64;
            } else if (objects[object].work[3] <= 511)
                objects[object].work[3] += 64;
            break;
        case 3:
            cameras[2].roll += objects[object].work[3];
            if (objects[object].work[3] < 0) {
                if (objects[object].work[3] > -512)
                    objects[object].work[3] -= 64;
            } else if (objects[object].work[3] <= 511)
                objects[object].work[3] += 64;
            break;
        }
}

void obj_base_explodes(s8 object)
{
    s16 places[4][3] = {{4480, 448, 0x1240}, {2816, 528, 0x1600}, {0x1800, 448, 0x1600}, {4480, 448, 0x1940}};
    s16 fires[8][3] = {{4480, 448, 0x1940}, {0x1A00, 1728, 0x1B00}, {0x18C0, 1408, 0x1900}, {0x1600, 960, 0x1900}, {7360, 1152, 0x1B00}, {0x1500, 1344, 0x1B00}, {0x1600, 960, 0x1D00}, {0x18C0, 1408, 0x1D00}};
    Vector middle, place;
    s32 i, fire;

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8000;
        objects[object].shape = 0;
        objects[object].radius = 512;
        objects[object].turn_order = 0;
        objects[object].model = 83;
        objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = 0x40000));
        objects[object].hidden = -1;
        objects[object].work[0] = 0;
        objects[object].work[1] = 128;
        message_wanted = 3;
    }
    switch (objects[object].step) {
    case 0:
        objects[object].work[1]--;
        if (!objects[object].work[1]) {
            objects[object].step++;
            no_lines = 1;
        }
        break;
    case 1:
        if (objects[object].hidden < 0)
            objects[object].hidden = 0;
        objects[object].position.x = places[objects[object].work[0]][0] + 0x1000 << 16;
        objects[object].position.y = -places[objects[object].work[0]][1] << 16;
        objects[object].position.z = places[objects[object].work[0]][2] + 0x1000 << 16;
        camera = 2;
        cameras[2].position.x = objects[object].position.x;
        cameras[2].position.y = objects[object].position.y;
        cameras[2].position.z = objects[object].position.z;
        objects[object].step++;
        if (objects[object].work[0] != 3) {
            cameras[2].yaw = slRandom();
            cameras[2].roll = (slRandom() & 0x3FFF) - 0x2000;
            objects[object].work[1] = 16;
            objects[object].work[2] = (fire = slRandom() & 3);
            base_explodes_camera(object, fire | -0x8000);
        } else {
            objects[object].work[1] = 48;
            objects[object].work[2] = 0;
            objects[object].work[3] = 0;
            cameras[2].distance = 0xA000000;
            cameras[2].height = 0;
            cameras[2].yaw = -0x2000;
            cameras[2].roll = -0x2000;
        }
        break;
    case 2:
        objects[object].work[1]--;
        base_explodes_camera(object, objects[object].work[2]);
        if (!objects[object].work[1]) {
            objects[object].work[0]++;
            if (objects[object].work[0] == 4) {
                objects[object].step = 3;
                new_object(56, &objects[object].position, 0, 1);
                objects[object].work[1] = 128;
                kill_all_objects();
            } else
                objects[object].step = 1;
        }
        break;
    case 3:
        objects[object].work[1]--;
        if (objects[object].work[1] <= 63)
            for (i = 0; i <= 7; i++) {
                middle.x = fires[0][0] + 0x1000 << 16;
                middle.y = -fires[0][1] << 16;
                middle.z = fires[0][2] + 0x1000 << 16;
                place.x = slMulFX(slRandom(), 0x4000000) + middle.x - 0x2000000;
                place.y = slMulFX(slRandom(), 0x4000000) + middle.y - 0x2000000;
                place.z = slMulFX(slRandom(), 0x4000000) + middle.z - 0x2000000;
                fire = new_object(15, &place, (slRandom() & 0x3000) | 0x8001, 1);
                if (fire >= 0) {
                    angles_between(&middle, &place, objects[fire].work);
                    objects[fire].work[2] = (slRandom() & 15) + 16;
                    objects[fire].sprite_scale = 0x40000;
                }
            }
        cameras[2].distance -= objects[object].work[3] << 16;
        if (objects[object].work[3] > -16)
            objects[object].work[3]--;
        if (!objects[object].work[1]) {
            camera = 0;
            for (i = 96; i <= 255; i++)
                building_hidden[i] = 1;
            load_map_around();
            no_new_objects = -1;
            clear_shots();
            free_objects_from_kind(1);
            new_object(13, &objects[object].position, 0, 1);
            no_lines = 0;
        }
        break;
    }
}

void obj_growing_light(s8 object)
{
    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8080;
        objects[object].shape = 0;
        objects[object].radius = 1024;
        objects[object].model = 576;
        objects[object].sprite_flags = 0;
        objects[object].color = 0x3910;
        objects[object].sprite_scale = 0;
        objects[object].work[0] = 2;
    } else
        switch (objects[object].step) {
        case 0:
            objects[object].sprite_scale += objects[object].work[0] << 8;
            if (objects[object].work[0] <= 1023)
                objects[object].work[0] += 32;
            if (objects[object].sprite_scale > 0x2FFFFF) {
                objects[object].step++;
                objects[object].model = 512;
                objects[object].color = 0x3900;
                objects[object].sprite_scale = 0;
                objects[object].work[0] = 0;
            }
            break;
        case 1:
            objects[object].sprite_scale += objects[object].work[0] << 8;
            if (objects[object].work[0] <= 511)
                objects[object].work[0] += 8;
            if (objects[object].sprite_scale > 0x3FFFFF) {
                objects[object].step++;
                objects[object].work[0] = 0;
            }
            break;
        case 2:
            objects[object].sprite_scale += objects[object].work[0] << 8;
            objects[object].work[0] -= 8;
            if (objects[object].sprite_scale <= 0)
                objects[object].flags = 0;
            break;
        }
}
