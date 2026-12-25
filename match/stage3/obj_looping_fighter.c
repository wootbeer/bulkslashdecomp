/* by itself: its declarations differ from the others' */
#include "stage.h"

extern Object objects[112];
extern u16 strength;
extern void aim_at_ship_or_player();
extern s32 angles_between();
extern s32 angles_to_vector();
extern s32 check_far();
extern s32 check_map();
extern s32 explode_object();
extern s32 free_object_parts();
extern s32 get_angles_to_player();
extern s32 rotate_matrix();
extern s32 shoot_if_seen();
extern s32 slCalcPoint();
extern void slLoadTranslate();
extern s32 slPopMatrix();
extern s32 slPushUnitMatrix();
extern s32 slRandom();

void obj_looping_fighter(s8 a0)
{
    Vector local;
    u8 local12[24];
    s16 local36[2];

    if (objects[a0].flags > 0) {
        objects[a0].flags |= -0x7CC0;
        objects[a0].hit_by |= -32640;
        objects[a0].shape = 0;
        objects[a0].radius = 16;
        objects[a0].turn_order = 7;
        objects[a0].model = 71;
        objects[a0].points = 10;
        objects[a0].life = 8;
        if (objects[a0].argument < 0)
            objects[a0].position.y = -0x2000000 - (slRandom() & 511) * 0x10000;
        get_angles_to_player(&objects[a0].position, local36);
        objects[a0].angle.y = local36[0];
        objects[a0].work[0] = 48;
        objects[a0].work[1] = 32;
    } else {
        if (check_far(&objects[a0].position) < 0 && objects[a0].age > 32)
            free_object_parts(a0);
        switch (objects[a0].step) {
        case 0:
            objects[a0].work[0]--;
            if (!objects[a0].work[0])
                objects[a0].step++;
            break;
        case 1:
            if (objects[a0].work[1] > 0)
                objects[a0].work[1]--;
            objects[a0].angle.z += 1024;
            if ((u16)objects[a0].angle.z == 0x8000) {
                objects[a0].step++;
                if (slRandom() < (strength >> 1) + 0x3000) {
                    slPushUnitMatrix();
                    slLoadTranslate(objects[a0].position.x, objects[a0].position.y, objects[a0].position.z);
                    rotate_matrix(objects[a0].turn_order, &objects[a0].angle);
                    slCalcPoint(-0x120000, 0, 0, &local);
                    slPopMatrix();
                    aim_at_ship_or_player(&objects[a0].position, local12);
                    angles_between(&objects[a0].position, local12, local36);
                    shoot_if_seen(a0, 3, &local, 0x8014, local36[0], local36[1]);
                }
            }
            break;
        case 2:
            if (objects[a0].work[1] <= 31)
                objects[a0].work[1]++;
            break;
        }
        angles_to_vector(objects[a0].angle.y, objects[a0].angle.z, objects[a0].work[1] * 0x8000, &objects[a0].speed);
        objects[a0].speed.y = 0;
        objects[a0].position.x += objects[a0].speed.x;
        objects[a0].position.y += objects[a0].speed.y;
        objects[a0].position.z += objects[a0].speed.z;
        if (!objects[a0].life || check_map(&objects[a0].position)) {
            local.z = 0;
            local.y = 0;
            local.x = 0;
            angles_between(&local, &objects[a0].speed, objects[a0].work);
            objects[a0].work[1] = -0x1000;
            objects[a0].work[2] = 32;
            objects[a0].argument = 0x1001;
            explode_object(a0);
        }
    }
}



