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

void obj_escort(s8 a0)
{
    s32 v50;
    Vector local;

    if (objects[a0].flags > 0) {
        objects[a0].flags |= -0x8000;
        objects[a0].hit_by |= 0x4000;
        objects[a0].shape = 0;
        objects[a0].radius = 32;
        objects[a0].angle.y = -0x4000;
        objects[a0].turn_order = 7;
        objects[a0].model = 74;
        objects[a0].life = 256;
        escort_objects[objects[a0].argument] = a0;
        objects[a0].work[0] = 0;
    } else {
        v50 = ship_object;
        if (ship_object >= 0) {
            slPushUnitMatrix();
            slTranslate(objects[v50].position.x, objects[v50].position.y, objects[v50].position.z);
            rotate_matrix(objects[v50].turn_order, &objects[v50].angle);
            if (objects[a0].argument)
                slTranslate(0, 0, 0x800000);
            else
                slTranslate(0, 0, -0x800000);
            slGetTranslate(&local);
            slPopMatrix();
            objects[a0].speed.x = local.x - objects[a0].position.x >> 5;
            objects[a0].speed.y = local.y - objects[a0].position.y >> 5;
            objects[a0].speed.z = local.z - objects[a0].position.z >> 5;
            objects[a0].work[1] = slSin(objects[a0].work[0]) >> 4;
            if (objects[a0].argument)
                objects[a0].work[0] += 512;
            else
                objects[a0].work[0] -= 512;
            objects[a0].angle.y = turn_angle(objects[a0].angle.y, objects[v50].angle.y + objects[a0].work[1], 512);
            objects[a0].angle.z = turn_angle(objects[a0].angle.z, objects[v50].angle.z, 512);
        }
        objects[a0].position.x += objects[a0].speed.x;
        objects[a0].position.y += objects[a0].speed.y;
        objects[a0].position.z += objects[a0].speed.z;
        if (!objects[a0].life || ship_object < 0) {
            objects[a0].argument = 0;
            scatter_object(a0);
        }
    }
}



