/* by itself: its declarations differ from the others' */
#include "stage.h"

extern Object objects[112];
extern s32 escort_objects[];
extern s32 ship_object;
extern s32 rotate_matrix();
extern s32 scatter_object();
extern void slGetTranslate();
extern s32 slPopMatrix();
extern s32 slPushUnitMatrix();
extern s32 slSin();
extern void slTranslate();
extern s32 turn_angle();

void obj_escort(s8 object)
{
    s32 ship;
    Vector place;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x8000;
        objects[object].hit_by |= 0x4000;
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].angle.y = -0x4000;
        objects[object].turn_order = 7;
        objects[object].model = 74;
        objects[object].life = 256;
        escort_objects[objects[object].argument] = object;
        objects[object].work[0] = 0;
    } else {
        ship = ship_object;
        if (ship_object >= 0) {
            slPushUnitMatrix();
            slTranslate(objects[ship].position.x, objects[ship].position.y, objects[ship].position.z);
            rotate_matrix(objects[ship].turn_order, &objects[ship].angle);
            if (objects[object].argument)
                slTranslate(0, 0, 0x800000);
            else
                slTranslate(0, 0, -0x800000);
            slGetTranslate(&place);
            slPopMatrix();
            objects[object].speed.x = place.x - objects[object].position.x >> 5;
            objects[object].speed.y = place.y - objects[object].position.y >> 5;
            objects[object].speed.z = place.z - objects[object].position.z >> 5;
            objects[object].work[1] = slSin(objects[object].work[0]) >> 4;
            if (objects[object].argument)
                objects[object].work[0] += 512;
            else
                objects[object].work[0] -= 512;
            objects[object].angle.y = turn_angle(objects[object].angle.y, objects[ship].angle.y + objects[object].work[1], 512);
            objects[object].angle.z = turn_angle(objects[object].angle.z, objects[ship].angle.z, 512);
        }
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        if (!objects[object].life || ship_object < 0) {
            objects[object].argument = 0;
            scatter_object(object);
        }
    }
}
