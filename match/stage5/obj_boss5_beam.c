/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void slTranslate();
extern u32 slSquart();
extern s32 slPushUnitMatrix();
extern s32 slPopMatrix();
extern s32 slMulFX();
extern void slLoadTranslate();
extern void slGetTranslate();
extern s32 slDivFX();
extern s32 rotate_matrix();
extern s32 new_object();
extern s32 free_object_parts();
extern void clip_to_boss5_hall();
extern s32 angles_between();
extern Object objects[112];
void obj_boss5_beam(s8 object)
{
    Vector end;
    ANGLE angles[2];
    Point distance;
    Matrix unused;
    s8 part, owner, light;
    s16 length;

    part = objects[object].after;
    if (objects[object].flags > 0) {
        objects[object].flags |= -0x8000;
        objects[object].shape = 0;
        objects[object].radius = 20;
        objects[object].turn_order = 13;
        objects[object].model = 105;
        objects[part].hit_by |= -0x7F80;
        objects[part].position.y = objects[part].position.z = 0;
        objects[part].shape = 2;
        objects[part].radius = 64;
        objects[part].height = 20;
        objects[part].turn_order = 0;
        objects[part].model = 109;
        objects[part].life = -1;
        objects[part].damage = 128;
        objects[part].damage_type = 1;
        objects[object].work[0] = 0;
        objects[object].work[1] = 128;
    }
    owner = objects[object].argument;
    slPushUnitMatrix();
    slLoadTranslate(objects[owner].position.x, objects[owner].position.y, objects[owner].position.z);
    rotate_matrix(objects[owner].turn_order, &objects[owner].angle);
    slTranslate(objects[object].speed.x, objects[object].speed.y, objects[object].speed.z);
    slGetTranslate(&objects[object].position);
    slPopMatrix();
    angles_between(&objects[owner].position, &objects[object].position, angles);
    objects[object].angle.y = angles[0];
    objects[object].angle.z = angles[1];
    switch (objects[object].step) {
    case 0:
        if (objects[object].work[0] < 16)
            objects[object].work[0]++;
        if (!--objects[object].work[1])
            objects[object].step++;
        break;
    case 1:
        if (objects[object].scale.y > 0) {
            objects[object].scale.y -= 0x2000;
            objects[object].scale.z = objects[object].scale.y;
            objects[part].scale.y = objects[part].scale.z = objects[object].scale.y;
            objects[part].height = slMulFX(objects[part].scale.y, 0x140000) >> 16;
        } else
            free_object_parts(object);
        break;
    }
    slPushUnitMatrix();
    slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
    rotate_matrix(objects[object].turn_order, &objects[object].angle);
    slTranslate(0x7800000, 0, 0);
    slGetTranslate(&end);
    slPopMatrix();
    clip_to_boss5_hall(&objects[object].position, &end, &end);
    if (objects[object].work[0] == 16) {
        light = new_object(77, &end, 0, 1);
        if (light >= 0) {
            objects[light].angle.y = objects[object].angle.y;
            objects[light].angle.z = objects[object].angle.z;
        }
    }
    distance.x = (end.x - objects[object].position.x) >> 16;
    distance.y = (end.y - objects[object].position.y) >> 16;
    distance.z = (end.z - objects[object].position.z) >> 16;
    length = slSquart(distance.x * distance.x + distance.y * distance.y + distance.z * distance.z) - 12;
    if (length < 0)
        length = 0;
    objects[part].scale.x = slDivFX(0x400000, ((length * objects[object].work[0]) >> 4) << 16);
    objects[part].radius = slMulFX(0x200000, objects[part].scale.x) >> 16;
    objects[part].position.x = (objects[part].radius << 16) + 0xC0000;
    objects[object].angle.x += 3072;
}


