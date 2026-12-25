/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void add_to_vector(), get_player_position(), scatter_in_space();
extern s32 angles_between(), angles_to_vector(), check_far(), free_object_parts(), new_shot(), slRandom(), turn_angle();
extern Object objects[112];
extern Player player;
void obj_stinger(s8 object)
{
    s8 tail;
    Vector place;
    s16 angles[2];

    tail = objects[object].after;
    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8160;
        objects[object].hit_by |= 0x8080;
        objects[object].shape = 0;
        objects[object].radius = 24;
        objects[object].turn_order = 7;
        objects[object].model = 48;
        objects[object].points = 10;
        objects[object].life = 16;
        objects[tail].turn_order = 0;
        objects[tail].model = 49;
        objects[tail].position.x = -0x80000;
        objects[tail].position.z = 0;
        objects[tail].position.y = 0;
        if (!objects[object].argument) {
            objects[object].position.y = player.position.y + (slRandom() - 0x8000) * 512;
            get_player_position(&objects[object].position, &place);
            angles_between(&objects[object].position, &place, angles);
            objects[object].angle.y = angles[0] + 0x1000 & 0xE000;
        }
        objects[object].age = ((u32)slRandom() >> 8) & 15;
        objects[object].step = 0;
        objects[object].work[8] = 2048;
    } else {
        switch (objects[object].step) {
        case 0:
            if (!(objects[object].age & 3)) {
                get_player_position(&objects[object].position, &place);
                angles_between(&objects[object].position, &place, angles);
                objects[object].work[2] = angles[0];
                objects[object].work[3] = angles[1];
            }
            objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], 256);
            objects[object].angle.z = turn_angle(objects[object].angle.z, objects[object].work[3], 256);
            if (objects[object].age > 32)
                objects[object].step++;
            break;
        case 1:
            objects[object].angle.z += 2048;
            if (objects[object].age > 64) {
                objects[object].step++;
                objects[tail].turn_order = 3;
            }
            break;
        case 2:
            if (objects[object].work[8])
                objects[object].work[8] -= 256;
            if (objects[tail].angle.z <= 0x5FFF)
                objects[tail].angle.z += 1024;
            if (objects[object].age > 96) {
                if (!(objects[object].hit & 256))
                    new_shot(0, &objects[object].position, 0x8014, objects[object].angle.y, objects[object].angle.z);
                objects[object].step++;
                objects[object].age = 0;
            }
            break;
        case 3:
            if (objects[object].age <= 31) {
                if (objects[object].work[8] <= 2047)
                    objects[object].work[8] += 128;
                if (objects[tail].angle.z)
                    objects[tail].angle.z -= 1024;
            } else if (objects[object].age <= 47) {
                objects[tail].turn_order = 0;
                objects[object].angle.z += 2048;
            } else {
                objects[object].turn_order = 13;
                if (objects[object].angle.x >= 0)
                    objects[object].angle.x += 2048;
                if (objects[object].work[8] <= 4095)
                    objects[object].work[8] += 128;
            }
            break;
        }
        angles_to_vector(objects[object].angle.y, objects[object].angle.z, objects[object].work[8] * 256, &objects[object].speed);
        add_to_vector(&objects[object].position, &objects[object].speed);
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        if (!objects[object].life)
            scatter_in_space(object);
    }
}


