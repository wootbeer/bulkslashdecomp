/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void add_to_vector(), carrier_rocket_open(), slGetMatrix(), slRotY(), slRotZ();
extern s32 angles_between(), angles_of_vector(), angles_to_vector(), check_far(), explode_object(), free_object_parts(), new_shot(), slPopMatrix(), slPushUnitMatrix(), slRandom();
extern Object objects[112];
extern Player player;
void obj_carrier_rocket(s8 object)
{
    s8 part, i;
    Vector unused;
    Matrix matrix;
    s16 angles[2];

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8160;
        objects[object].hit_by |= 0x8080;
        objects[object].shape = 2;
        objects[object].radius = 64;
        objects[object].height = 20;
        objects[object].turn_order = 7;
        objects[object].model = 58;
        objects[object].points = 20;
        objects[object].life = 64;
        part = objects[object].after;
        if (part > 0) {
            for (i = 0; i <= 2; i++) {
                objects[part].flags |= 64;
                objects[part].model = i + 59;
                objects[part].position.x = -0x100000;
                objects[part].position.z = 0;
                objects[part].position.y = 0;
                part = objects[part].after;
            }
        }
        if (!objects[object].argument) {
            angles_between(&objects[object].position, &player.position, angles);
            objects[object].angle.y = objects[object].work[2] = angles[0] + 2048 & 0xF000;
            objects[object].angle.z = objects[object].work[3] = angles[1] + 2048 & 0xF000;
        }
        objects[object].work[4] = 0;
    }
    switch (objects[object].step) {
    case 0:
        if (objects[object].work[4] <= 2047)
            objects[object].work[4] += 128;
        if (objects[object].age > 64) {
            objects[object].step++;
            objects[object].age = 0;
            carrier_rocket_open(object);
        }
        break;
    case 1:
        if (objects[object].age > 8) {
            if (!(objects[object].age & 7)) {
                slPushUnitMatrix();
                slRotY(objects[object].angle.y);
                slRotZ((s16)(objects[object].angle.z + 0x4000));
                slRotY((s16)slRandom());
                slGetMatrix(&matrix);
                angles_of_vector(&matrix, angles);
                if (!(objects[object].hit & 256))
                    new_shot(1, &objects[object].position, 0x100A, angles[0], angles[1]);
                slPopMatrix();
            }
            if (objects[object].age > 32)
                objects[object].step++;
        }
        break;
    case 2:
        if (objects[object].work[4] <= 0x17FF)
            objects[object].work[4] += 128;
        break;
    }
    angles_to_vector(objects[object].angle.y, objects[object].angle.z, objects[object].work[4] * 256, &objects[object].speed);
    add_to_vector(&objects[object].position, &objects[object].speed);
    if (check_far(&objects[object].position) < 0)
        free_object_parts(object);
    if (!objects[object].life) {
        carrier_rocket_open(object);
        objects[object].argument = 9;
        objects[object].work[0] = objects[object].angle.y;
        objects[object].work[1] = objects[object].angle.z;
        objects[object].work[2] = objects[object].work[4] >> 8;
        explode_object(object);
    }
}



