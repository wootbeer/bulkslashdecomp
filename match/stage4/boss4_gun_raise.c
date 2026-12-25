/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Object objects[112];
extern s32 rotate_matrix(), slPopMatrix(), slPushUnitMatrix();
extern void slGetTranslate(), slLoadTranslate(), slTranslate();
void boss4_gun_raise(s8 object, s32 height)
{
    slPushUnitMatrix();
    slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
    rotate_matrix(objects[object].turn_order, &objects[object].angle);
    slTranslate(0, height, 0);
    slGetTranslate(&objects[object].position);
    slPopMatrix();
}



