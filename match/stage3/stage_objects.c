/* Stage objects */
#include "stage.h"

typedef struct { u16 f0; } Of_strength;
extern Object objects[112];
extern Player player;
extern s32 ship_object;
extern Of_strength strength;
extern s32 angles_between(), check_far(), explode_object(), free_object_parts(), rotate_matrix(), shoot_if_seen(), slMulFX(), slPopMatrix();
extern s32 slPushUnitMatrix(), slRandom(), slSin(), turn_angle();
extern void slGetTranslate(), slTranslate();

void aim_at_ship_or_player(position2, x_y_z)
    Vector *position2;
    Vector *x_y_z;
{
    s32 object, dx, dz;

    if (ship_object >= 0) {
        object = ship_object;
        dx = objects[object].position.x - position2->x;
        if (dx < 0)
            dx = -dx;
        if (dx <= 0x3FFFFFF) {
            dz = objects[object].position.z - position2->z;
            if (dz < 0)
                dz = -dz;
            if (dz <= 0x3FFFFFF) {
                x_y_z->x = objects[object].position.x;
                x_y_z->y = objects[object].position.y;
                x_y_z->z = objects[object].position.z;
            } else {
                x_y_z->x = player.position.x;
                x_y_z->y = player.position.y;
                x_y_z->z = player.position.z;
            }
        } else {
            x_y_z->x = player.position.x;
            x_y_z->y = player.position.y;
            x_y_z->z = player.position.z;
        }
    } else {
        x_y_z->x = player.position.x;
        x_y_z->y = player.position.y;
        x_y_z->z = player.position.z;
    }
}

void obj_floating_gun(s8 object)
{
    s16 values[2];
    u8 values2[12];

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7CC0;
        objects[object].hit_by |= -32640;
        objects[object].shape = 0;
        objects[object].radius = 48;
        objects[object].turn_order = 7;
        objects[object].model = 70;
        objects[object].points = 10;
        objects[object].life = 128;
        if (objects[object].argument < 0)
            objects[object].position.y = -0x2000000 - (slRandom() & 511) * 0x10000;
        objects[object].position.y = -0x2000000;
        objects[object].work[0] = slRandom();
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        objects[object].position.y += slMulFX(slSin(objects[object].work[0]), 0x10000);
        objects[object].work[0] += 1024;
        if (!(objects[object].age & 3)) {
            aim_at_ship_or_player(&objects[object].position, values2);
            angles_between(&objects[object].position, values2, values);
            objects[object].work[2] = values[0];
            objects[object].work[3] = values[1];
        }
        objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], 512);
        objects[object].angle.z = turn_angle(objects[object].angle.z, objects[object].work[3], 512);
        if (!(objects[object].age & 7) && slRandom() < (strength.f0 >> 2) + 2048) {
            slPushUnitMatrix();
            slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
            rotate_matrix(7, &objects[object].angle);
            slTranslate(0x280000, 0, 0);
            slGetTranslate(values2);
            shoot_if_seen(object, 3, values2, 0x8014, objects[object].angle.y, objects[object].angle.z);
            slPopMatrix();
        }
        if (!objects[object].life) {
            objects[object].number = 0;
            objects[object].argument = 9;
            objects[object].work[0] = 0;
            objects[object].work[1] = -0x4000;
            objects[object].work[2] = 8;
            explode_object(object);
        }
    }
}
