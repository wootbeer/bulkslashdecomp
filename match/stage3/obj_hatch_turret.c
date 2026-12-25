/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void slLoadTranslate(), slTranslate();
extern s32 abs(), check_far(), free_object_parts(), get_angles_to_player(), new_shot(), new_shots_fan(), put_on_ground(), remove_object_part(), rotate_matrix(), scatter_object(), slCalcPoint(), slPopMatrix(), slPushUnitMatrix(), slRandom(), turn_angle(), turn_angle_limited();
extern Object objects[112];
extern Player player;
extern u16 strength;
void obj_hatch_turret(s8 object)
{
    s8 gun;
    s16 angles[2];
    Vector place;

    gun = objects[object].after;
    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8120;
        put_on_ground(object);
        objects[object].turn_order = 7;
        objects[object].model = 82;
        objects[object].work[0] = 8;
        objects[object].work[1] = 0;
        objects[object].angle.z = -0x8000;
        objects[gun].flags |= 64;
        objects[gun].turn_order = 7;
        objects[gun].model = 83;
        objects[gun].hidden = -1;
        objects[gun].shape = 0;
        objects[gun].radius = 32;
        objects[gun].position.x = 0;
        objects[gun].position.y = -0x210000;
        objects[gun].position.z = 0;
        objects[gun].points = 50;
        objects[gun].life = 128;
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        switch (objects[object].step) {
        case 0:
            if (objects[object].work[8] > 0)
                objects[object].work[8]--;
            else {
                objects[gun].hit_by &= 0x7F7F;
                objects[gun].hidden = -1;
            }
            if (abs(objects[object].position.x - player.position.x) < 0x2000000 && abs(objects[object].position.z - player.position.z) < 0x2000000) {
                objects[object].step++;
                objects[gun].hit_by |= 0x8080;
                objects[gun].hidden = 0;
            }
            break;
        case 1:
            if (abs(objects[object].position.x - player.position.x) > 0x2000000 || abs(objects[object].position.z - player.position.z) > 0x2000000)
                objects[object].step = 0;
            if (objects[object].work[8] <= 31) {
                objects[object].work[8] += 2;
                if (objects[object].work[8] > 32)
                    objects[object].work[8] = 32;
            }
            if (!(objects[object].age & 3)) {
                get_angles_to_player(&objects[object].position, angles);
                objects[object].work[2] = angles[0];
                objects[object].work[3] = angles[1];
            }
            objects[gun].angle.y = turn_angle(objects[gun].angle.y, objects[object].work[2], 512);
            objects[gun].angle.z = turn_angle_limited(objects[gun].angle.z, objects[object].work[3], 512, 0x2000);
            if (!(objects[object].age & 31) && slRandom() < (strength >> 1) + 0x4000) {
                if (strength >= 0x4000)
                    objects[object].work[1] = 3;
                else
                    objects[object].work[1] = 1;
            }
            if (objects[object].work[1] && !(objects[object].age & 3) && objects[object].work[8] == 32) {
                if (!(objects[object].hit & 256)) {
                    slPushUnitMatrix();
                    slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                    rotate_matrix(objects[object].turn_order, &objects[object].angle);
                    slTranslate(0, -0x210000, 0);
                    rotate_matrix(objects[gun].turn_order, &objects[gun].angle);
                    slCalcPoint(0x440000, -0x40000, 0x1C0000, &place);
                    if (strength <= 0x7FFF)
                        new_shot(0, &place, 0x8118, objects[gun].angle.y, objects[gun].angle.z);
                    else
                        new_shots_fan(0, &place, 0x8118, objects[gun].angle.y, objects[gun].angle.z, 2);
                    slCalcPoint(0x440000, -0x40000, -0x1C0000, &place);
                    if (strength <= 0x7FFF)
                        new_shot(0, &place, 0x8118, objects[gun].angle.y, objects[gun].angle.z);
                    else
                        new_shots_fan(0, &place, 0x8118, objects[gun].angle.y, objects[gun].angle.z, 2);
                    slPopMatrix();
                }
                objects[object].work[1]--;
            }
            break;
        }
        objects[object].angle.z = (32 - objects[object].work[8]) << 10;
        if (!objects[gun].life && objects[object].step >= 0) {
            objects[object].number = 0;
            objects[object].step = -1;
            remove_object_part(object, 1);
            objects[gun].number = 0;
            objects[gun].argument = 0;
            scatter_object(gun);
        }
    }
}



