/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void slTranslate();
extern s32 slSquartFX();
extern s32 slPushUnitMatrix();
extern s32 slPopMatrix();
extern s32 slMulFX();
extern void slLoadTranslate();
extern void slGetTranslate();
extern s32 slDivFX();
extern Object objects[112];
void point_ahead_of_object(s8 object, Vector *point, s32 distance)
{
    s32 x, y, speed;
    Vector way;

    x = slMulFX(objects[object].speed.x, objects[object].speed.x);
    y = slMulFX(objects[object].speed.y, objects[object].speed.y);
    speed = slSquartFX(x + y + slMulFX(objects[object].speed.z, objects[object].speed.z));
    if (speed) {
        slPushUnitMatrix();
        slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
        way.x = slDivFX(speed, slMulFX(objects[object].speed.x, distance));
        way.y = slDivFX(speed, slMulFX(objects[object].speed.y, distance));
        way.z = slDivFX(speed, slMulFX(objects[object].speed.z, distance));
        slTranslate(way.x, way.y, way.z);
        slGetTranslate(point);
        slPopMatrix();
    } else {
        point->x = objects[object].position.x;
        point->y = objects[object].position.y;
        point->z = objects[object].position.z;
    }
}


