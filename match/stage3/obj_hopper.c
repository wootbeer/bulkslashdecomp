/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void slGetTranslate(), slRotY(), slTranslate();
extern s32 angles_to_vector(), check_far(), check_map(), explode_object(), free_object_parts(), get_angles_to_player(), get_ground_type(), get_map_height(), put_on_ground(), scatter_object(), shoot_if_seen(), slDivFX(), slMulFX(), slPopMatrix(), slPushUnitMatrix(), slRandom(), slSquartFX();
extern Object objects[112];
void obj_hopper(s8 object)
{
    s32 speed, height;
    Vector place, ahead;
    s16 angles[2];

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8140;
        objects[object].hit_by |= 0x8080;
        put_on_ground(object);
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].turn_order = 2;
        objects[object].model = 68;
        objects[object].points = 5;
        objects[object].life = 64;
        objects[object].position.y -= 0x1E0000;
        objects[object].work[0] = (slRandom() & 7) + 1;
        get_angles_to_player(&objects[object].position, angles);
        objects[object].angle.y = (slRandom() & 0x1FFF) + angles[0] - 0x1000;
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        switch (objects[object].step) {
        case 0:
            objects[object].work[0]--;
            if (!objects[object].work[0]) {
                objects[object].step++;
                angles_to_vector(objects[object].angle.y, 0, 0x40000, &objects[object].speed);
                objects[object].speed.y = slMulFX(slRandom(), -0x100000) - 0x100000;
                objects[object].frame++;
            }
            break;
        case 1:
            slPushUnitMatrix();
            slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
            speed = slSquartFX(slMulFX(objects[object].speed.x, objects[object].speed.x) + slMulFX(objects[object].speed.z, objects[object].speed.z));
            if (speed) {
                ahead.x = slDivFX(speed, slMulFX(objects[object].speed.x, 0x200000));
                ahead.z = slDivFX(speed, slMulFX(objects[object].speed.z, 0x200000));
            } else {
                ahead.x = 0;
                ahead.z = 0;
            }
            slTranslate(ahead.x, 0, ahead.z);
            slGetTranslate(&place);
            slPopMatrix();
            if (check_map(&place)) {
                objects[object].position.x -= objects[object].speed.x;
                objects[object].position.z -= objects[object].speed.z;
                objects[object].speed.x = -objects[object].speed.x;
                objects[object].speed.z = -objects[object].speed.z;
            }
            if (objects[object].speed.y < 0 && objects[object].speed.y + 0x10000 >= 0) {
                slPushUnitMatrix();
                slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                slRotY((s16)-objects[object].angle.y);
                slTranslate(-0x80000, -0x240000, 0);
                slGetTranslate(&place);
                slPopMatrix();
                shoot_if_seen(object, 0, &place, 18, objects[object].angle.y, objects[object].angle.z);
            }
            objects[object].speed.y += 0x10000;
            height = get_map_height(&objects[object].position);
            if (((height & 0x7F00) >> 8) * -0x100000 > objects[object].position.y + 0x1E0000 && (((height & 0x7F00) >> 8) + (height & 127)) * -0x100000 < objects[object].position.y + 0x1E0000 || objects[object].position.y >= -0x1E0000) {
                if (objects[object].speed.y > 0) {
                    objects[object].step = 0;
                    objects[object].position.y = (((height & 0x7F00) >> 8) + (height & 127)) * -0x100000 - 0x1E0000;
                    objects[object].speed.y = 0;
                    objects[object].work[0] = 4;
                    objects[object].frame = 0;
                    if (get_ground_type(&objects[object].position) < 0) {
                        objects[object].argument = 0x4000;
                        explode_object(object);
                        return;
                    }
                }
            }
            objects[object].position.x += objects[object].speed.x;
            objects[object].position.y += objects[object].speed.y;
            objects[object].position.z += objects[object].speed.z;
            break;
        }
        if (!objects[object].life) {
            objects[object].number = 0;
            objects[object].work[0] = objects[object].angle.y - 0x4000;
            objects[object].work[1] = 0;
            objects[object].work[2] = 8;
            objects[object].work[8] = objects[object].angle.y + 0x4000;
            objects[object].work[9] = 0;
            objects[object].work[10] = 8;
            objects[object].argument = 0x2005;
            scatter_object(object);
        }
    }
}



