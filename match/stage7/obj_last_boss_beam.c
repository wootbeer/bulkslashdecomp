/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Object objects[112];
extern Player player;
extern s32 free_object_parts();
extern s32 rotate_matrix();
extern s32 slDivFX();
extern void slGetTranslate();
extern void slLoadMatrix();
extern s32 slMulFX();
extern s32 slPopMatrix();
extern s32 slPushUnitMatrix();
extern u32 slSquart();
extern void slTranslate();
extern void stop_at_last_room();
extern s32 sound_play_2(s32);
extern s32 sound_play_2();
void obj_last_boss_beam(s8 object)
{
    s8 beam = objects[object].after;
    s8 tip = objects[beam].after;
    s16 size;
    FIXED length;
    Vector start, end;
    ANGLE unused[2];
    s16 way[3];
    Matrix unused_matrix;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x8000;
        objects[object].shape = 0;
        objects[object].radius = 20;
        objects[object].turn_order = 13;
        objects[object].model = 131;
        objects[beam].hit_by |= 0x8080;
        objects[beam].position.y = objects[beam].position.z = 0;
        objects[beam].shape = 2;
        objects[beam].radius = 64;
        objects[beam].height = 20;
        objects[beam].turn_order = 0;
        objects[beam].model = 130;
        objects[beam].life = -1;
        objects[beam].damage = 128;
        objects[beam].damage_type = 1;
        objects[tip].position.y = objects[tip].position.z = 0;
        objects[tip].shape = 0;
        objects[tip].radius = 20;
        objects[tip].turn_order = 2;
        objects[tip].angle.y = -0x8000;
        objects[tip].model = 131;
        objects[object].work[0] = 0;
        objects[object].work[1] = 128;
        sound_play_2(21);
    }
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
            objects[beam].scale.y = objects[beam].scale.z = objects[tip].scale.y = objects[tip].scale.z = objects[object].scale.y;
            objects[beam].height = slMulFX(objects[beam].scale.y, 0x140000) >> 16;
        } else
            free_object_parts(object);
        break;
    }
    slPushUnitMatrix();
    slLoadMatrix(&objects[objects[object].parent].matrix);
    slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
    slGetTranslate(&start);
    rotate_matrix(objects[object].turn_order, &objects[object].angle);
    slTranslate(0x7C00000, 0, 0);
    slGetTranslate(&end);
    slPopMatrix();
    stop_at_last_room(&start, &end, &end);
    if ((s8)objects[beam].hit < 0) {
        end.x = player.position.x;
        end.y = player.position.y;
        end.z = player.position.z;
    }
    way[0] = (end.x - start.x) >> 16;
    way[1] = (end.y - start.y) >> 16;
    way[2] = (end.z - start.z) >> 16;
    size = slSquart(way[0] * way[0] + way[1] * way[1] + way[2] * way[2]) - 24;
    if (size < 0)
        size = 0;
    length = (size * objects[object].work[0] >> 4) << 16;
    objects[beam].scale.x = slDivFX(0x400000, length);
    objects[beam].radius = slMulFX(0x200000, objects[beam].scale.x) >> 16;
    objects[beam].position.x = (objects[beam].radius << 16) + 0xC0000;
    objects[object].angle.x += 0xC00;
    objects[tip].position.x = length + 0x180000;
}


