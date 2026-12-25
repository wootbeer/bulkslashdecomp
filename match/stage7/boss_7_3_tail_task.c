/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void slUnitAngle();
extern void slTranslate();
extern s32 slPushUnitMatrix();
extern s32 slPushMatrix();
extern s32 slPopMatrix();
extern void slLoadTranslate();
extern void slLoadMatrix();
extern void slGetTranslate();
extern s32 slCalcPoint();
extern s32 rotate_matrix();
extern s32 angles_between();
extern Object objects[112];
void boss_7_3_tail_task(s8 part)
{
    s16 object;
    Vector base, tip;
    ANGLE angles[2];

    object = part;
    part = objects[part].after;
    part = objects[part].after;
    part = objects[part].after;
    part = objects[part].after;
    part = objects[part].after;
    part = objects[part].after;
    part = objects[part].after;
    slPushUnitMatrix();
    slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
    rotate_matrix(objects[object].turn_order, &objects[object].angle);
    while (part >= 0) {
        slTranslate(objects[part].position.x, objects[part].position.y, objects[part].position.z);
        slGetTranslate(&base);
        slPushMatrix();
        slLoadMatrix(&objects[part].matrix);
        slCalcPoint(0, 0x300000, 0, &tip);
        slPopMatrix();
        angles_between(&tip, &base, angles);
        if (tip.y > -0x100000) {
            tip.y = -0x100000;
            angles_between(&tip, &base, angles);
        }
        objects[part].angle.y = angles[0];
        objects[part].angle.z = angles[1] - 0x4000;
        slUnitAngle(0);
        rotate_matrix(objects[part].turn_order, &objects[part].angle);
        part = objects[part].after;
    }
    slPopMatrix();
}


