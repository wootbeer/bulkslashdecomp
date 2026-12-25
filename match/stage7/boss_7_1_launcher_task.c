/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 slPushMatrix();
extern s32 slPopMatrix();
extern void slLoadMatrix();
extern s32 slCalcPoint();
extern s32 new_shot();
extern s32 boss_7_check_part();
extern s32 angles_of_vector();
extern Object objects[112];
s32 boss_7_1_launcher_task(s32 object, s32 launcher)
{
    s16 heights[4] = { 0, -16, 0, 16 };
    Vector from;
    ANGLE angle[2];

    launcher = boss_7_check_part(object, launcher);
    if (launcher >= 0 && objects[object].work[28]) {
        slPushMatrix();
        slLoadMatrix(&objects[launcher].matrix);
        slCalcPoint(0x100000, heights[objects[object].work[28]] << 16, 0, &from);
        angles_of_vector(&objects[launcher].matrix, angle);
        new_shot(1, &from, 0x100C, angle[0], angle[1]);
        slPopMatrix();
    }
    return launcher;
}


