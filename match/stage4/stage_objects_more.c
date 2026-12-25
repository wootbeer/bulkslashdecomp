/* Stage objects more */
#include "stage.h"

extern Object objects[112];
extern Player player;
extern u16 strength;
extern void scatter_in_space(), slGetTranslate(), slTranslate();
extern s32 abs(), check_far(), free_object_parts(), get_angles_to_player(), new_object(), new_shot(), put_on_ground(), rotate_matrix();
extern s32 slPopMatrix(), slPushUnitMatrix(), slRandom(), turn_angle();

void obj_ground_gun(s8 object)
{
    s16 angles[2];
    s32 value;
    Vector place;

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8160;
        objects[object].hit_by |= 0x8080;
        put_on_ground(object);
        objects[object].shape = 0;
        objects[object].radius = 24;
        objects[object].turn_order = 2;
        objects[object].model = 77;
        objects[object].points = 60;
        objects[object].life = 64;
        objects[object].position.y -= 0x1C0000;
        objects[object].work[0] = 8;
        objects[object].work[1] = 0;
    } else {
        if (!(objects[object].age & 3)) {
            get_angles_to_player(&objects[object].position, angles);
            objects[object].work[2] = angles[0];
            objects[object].work[3] = angles[1];
            if (objects[object].work[3] > 0x2000)
                objects[object].work[3] = 0x2000;
            if (objects[object].work[3] < -0x2000)
                objects[object].work[3] = -0x2000;
        }
        objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], 512);
        objects[object].angle.z = turn_angle(objects[object].angle.z, objects[object].work[3], 512);
        if (!(objects[object].age & 7)) {
            value = slRandom();
            if (value <= 0x1FFF) {
                objects[object].work[0] = 1;
                if (value <= 0x17FF) {
                    place.x = abs(player.position.x - objects[object].position.x);
                    place.y = abs(player.position.y - objects[object].position.y);
                    place.z = abs(player.position.z - objects[object].position.z);
                    if (place.x <= 0x37FFFFF && place.y <= 0x37FFFFF && place.z <= 0x37FFFFF)
                        objects[object].work[0] = 12;
                }
            }
        }
        if (!(objects[object].age & 3) && objects[object].work[0]) {
            objects[object].work[0]--;
            if (!(objects[object].hit & 256)) {
                slPushUnitMatrix();
                rotate_matrix(2, &objects[object].angle);
                slTranslate(0x180000, 0, 0);
                slGetTranslate(&place);
                place.x += objects[object].position.x;
                place.y += objects[object].position.y;
                place.z += objects[object].position.z;
                angles[0] = objects[object].angle.y;
                angles[1] = objects[object].angle.z;
                if (objects[object].work[0]) {
                    objects[object].work[2] += (u32)((s16)slRandom() * 0x3000) >> 16;
                    objects[object].work[3] += (u32)((s16)slRandom() * 0x3000) >> 16;
                }
                new_shot(3, &place, 0x8110, objects[object].angle.y, objects[object].angle.z);
                slPopMatrix();
            }
        }
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        if (!objects[object].life) {
            objects[object].number = 0;
            if (objects[object].argument)
                if (strength <= 0x3FFF)
                    new_object(24, &objects[object].position, 3, 0);
                else
                    new_object(24, &objects[object].position, 2, 0);
            objects[object].argument = 0;
            scatter_in_space(object);
        }
    }
}
