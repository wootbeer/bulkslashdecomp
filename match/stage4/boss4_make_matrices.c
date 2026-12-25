/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void slGetMatrix(), slLoadMatrix(), slLoadTranslate(), slTranslate(), slUnitAngle();
extern s32 rotate_matrix(), slPopMatrix(), slPushUnitMatrix();
extern Object objects[112];
extern Matrix boss4_matrices[];
void boss4_make_matrices(s8 object)
{
    slPushUnitMatrix();
    while (object >= 0) {
        if (objects[object].index)
            slLoadMatrix(&boss4_matrices[objects[object].parent]);
        if (objects[object].matrix_flags < 0)
            slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
        else
            slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
        if ((s8)objects[object].matrix_flags < 0)
            slUnitAngle(0);
        rotate_matrix(objects[object].turn_order, &objects[object].angle);
        slGetMatrix(&boss4_matrices[objects[object].index]);
        object = objects[object].after;
    }
    slPopMatrix();
}



