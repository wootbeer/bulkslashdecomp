/* by itself: its declarations differ from the others' */
#include "stage.h"

extern Object objects[112];
extern u16 strength;
extern void aim_at_ship_or_player();
extern s32 angles_between();
extern s32 angles_to_vector();
extern s32 check_far();
extern s32 check_map();
extern s32 explode_object();
extern s32 free_object_parts();
extern s32 get_angles_to_player();
extern s32 rotate_matrix();
extern s32 shoot_if_seen();
extern s32 slCalcPoint();
extern void slLoadTranslate();
extern s32 slPopMatrix();
extern s32 slPushUnitMatrix();
extern s32 slRandom();

void obj_looping_fighter(s8 object)
{
    Vector place;
    Vector target, unused;
    s16 angles[2];

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7CC0;
        objects[object].hit_by |= -32640;
        objects[object].shape = 0;
        objects[object].radius = 16;
        objects[object].turn_order = 7;
        objects[object].model = 71;
        objects[object].points = 10;
        objects[object].life = 8;
        if (objects[object].argument < 0)
            objects[object].position.y = -0x2000000 - (slRandom() & 511) * 0x10000;
        get_angles_to_player(&objects[object].position, angles);
        objects[object].angle.y = angles[0];
        objects[object].work[0] = 48;
        objects[object].work[1] = 32;
    } else {
        if (check_far(&objects[object].position) < 0 && objects[object].age > 32)
            free_object_parts(object);
        switch (objects[object].step) {
        case 0:
            objects[object].work[0]--;
            if (!objects[object].work[0])
                objects[object].step++;
            break;
        case 1:
            if (objects[object].work[1] > 0)
                objects[object].work[1]--;
            objects[object].angle.z += 1024;
            if ((u16)objects[object].angle.z == 0x8000) {
                objects[object].step++;
                if (slRandom() < (strength >> 1) + 0x3000) {
                    slPushUnitMatrix();
                    slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                    rotate_matrix(objects[object].turn_order, &objects[object].angle);
                    slCalcPoint(-0x120000, 0, 0, &place);
                    slPopMatrix();
                    aim_at_ship_or_player(&objects[object].position, &target);
                    angles_between(&objects[object].position, &target, angles);
                    shoot_if_seen(object, 3, &place, 0x8014, angles[0], angles[1]);
                }
            }
            break;
        case 2:
            if (objects[object].work[1] <= 31)
                objects[object].work[1]++;
            break;
        }
        angles_to_vector(objects[object].angle.y, objects[object].angle.z, objects[object].work[1] * 0x8000, &objects[object].speed);
        objects[object].speed.y = 0;
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        if (!objects[object].life || check_map(&objects[object].position)) {
            place.z = 0;
            place.y = 0;
            place.x = 0;
            angles_between(&place, &objects[object].speed, objects[object].work);
            objects[object].work[1] = -0x1000;
            objects[object].work[2] = 32;
            objects[object].argument = 0x1001;
            explode_object(object);
        }
    }
}
