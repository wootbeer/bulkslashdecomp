/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 angles_to_vector();
extern Object objects[112];
extern ANGLE slAtan();
void boss1_bend_leg(s32 foot, s16 bend, s16 angle)
{
    s32 x, y, dx, dy;

    objects[foot].angle.y = angle = slAtan(objects[foot].position.x, objects[foot].position.z - (objects[foot].work[1] << 16)) - 0x8000;
    x = objects[foot].position.x;
    y = objects[foot].position.y;
    foot = objects[foot].after;
    objects[foot].angle.z = 0x2800 - bend;
    angles_to_vector(0, objects[foot].angle.z + 0x3000, 0x870000, &objects[foot].position);
    dx = x += objects[foot].position.x;
    dy = y += objects[foot].position.y;
    foot = objects[foot].after;
    objects[foot].angle.y = angle;
    dy -= objects[foot].position.y;
    dx -= objects[foot].position.x;
    if (dx < 0)
        dx = -dx;
    objects[foot].angle.z = objects[foot].work[2] + slAtan(dx, dy);
}





