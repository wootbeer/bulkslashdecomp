/* by itself: its declarations differ from the others' */
#include "stage.h"

extern s32 slCalcPoint();
extern s32 angles_to_vector();
extern void slBezier(), slLoadTranslate();
extern s32 direction_to_angles(), rotate_matrix(), slPopMatrix(), slPushUnitMatrix();
extern Object objects[112];
extern u32 slSquart();
void boss_bend_tube(s32 from, s32 to, s32 part)
{
    s16 angles[2];
    Vector old, unused, start, start_pull, end_pull, end;
    s16 i, yaw, turn;
    s32 at, value;

    slPushUnitMatrix();
    angles_to_vector(objects[from].angle.y, objects[from].angle.z - 0x4000, 0x80000, &start);
    angles_to_vector(objects[from].angle.y, objects[from].angle.z - 0x4000, 0x380000, &start_pull);
    slLoadTranslate(objects[to].position.x, objects[to].position.y, objects[to].position.z);
    rotate_matrix(7, &objects[to].angle);
    slCalcPoint(0x640000, -0x500000, 0, &end);
    slCalcPoint(0x640000, -0x800000, 0, &end_pull);
    start.x += objects[from].position.x;
    start.y += objects[from].position.y;
    start.z += objects[from].position.z;
    start_pull.x += objects[from].position.x;
    start_pull.y += objects[from].position.y;
    start_pull.z += objects[from].position.z;
    yaw = objects[from].angle.y;
    turn = objects[to].angle.y - yaw >> 3;
    old.x = start.x;
    old.y = start.y;
    old.z = start.z;
    at = 0x1000;
    for (i = 0; i <= 7; i++) {
        slBezier(&start, &start_pull, &end_pull, &end, at, &objects[part].position);
        at += 0x2000;
        old.x -= objects[part].position.x;
        old.y -= objects[part].position.y;
        old.z -= objects[part].position.z;
        value = -old.y;
        old.y = old.x;
        old.x = value;
        direction_to_angles(&old, angles);
        objects[part].angle.x = angles[0];
        objects[part].angle.z = angles[1];
        value = (s16)((u32)old.x >> 16) * (s16)((u32)old.x >> 16) + (s16)((u32)old.y >> 16) * (s16)((u32)old.y >> 16) + (s16)((u32)old.z >> 16) * (s16)((u32)old.z >> 16);
        value = slSquart(value) << 12;
        objects[part].scale.y = value;
        old.x = objects[part].position.x;
        old.y = objects[part].position.y;
        old.z = objects[part].position.z;
        yaw += turn;
        objects[part].angle.y = yaw;
        part = objects[part].after;
    }
    slPopMatrix();
}



