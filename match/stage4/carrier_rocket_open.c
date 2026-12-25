/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Object objects[112];
extern s32 angles_of_vector(), explode_object(), slPopMatrix(), slPushUnitMatrix();
extern void slGetMatrix(), slRotY(), slRotZ();
void carrier_rocket_open(s8 object)
{
    s8 part;
    Matrix matrix;
    s16 angles[2];

    if (objects[object].after >= 0) {
        slPushUnitMatrix();
        slRotY(objects[object].angle.y);
        slRotZ((s16)(objects[object].angle.z + 0x4000));
        slRotY(-0x5555);
        part = objects[object].after;
        while (part > 0) {
            slGetMatrix(&matrix);
            angles_of_vector(&matrix, angles);
            objects[part].work[0] = angles[0];
            objects[part].work[1] = angles[1];
            objects[part].work[2] = 16;
            objects[part].argument = 9;
            slRotY(-0x5555);
            part = objects[part].after;
        }
        slPopMatrix();
        explode_object(objects[object].after);
        objects[object].flags &= ~4;
        objects[object].parts = 1;
        objects[object].after = -1;
    }
}



