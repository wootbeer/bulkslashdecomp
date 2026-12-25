/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 __ashrsi3();
extern void slGetMatrix(), slGetTranslate(), slLoadMatrix(), slRotY();
extern s32 angles_of_vector(), boss4_gun_raise(), check_far(), explode_object(), free_object_parts(), new_shot(), rotate_matrix(), slPopMatrix(), slPushMatrix(), slPushUnitMatrix(), slRandom(), slTranslate();
extern Object objects[112];
extern s8 object_destroyed[];
void obj_boss4_six_way_gun(s8 object)
{
    s32 i, value;
    s32 angle, boss;
    Vector place;
    s16 angles[2];
    Matrix matrix;

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8040;
        objects[object].matrix_flags |= 1;
        objects[object].hit_by |= 0x8880;
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].turn_order = 4;
        objects[object].model = 131;
        objects[object].points = 10;
        objects[object].life = 16;
        boss4_gun_raise(object, -0x1E0000);
    } else {
        if (check_far(&objects[object].matrix.place) < 0)
            free_object_parts(object);
        boss = objects[object].argument;
        value = objects[boss].work[16];
        if (value >> objects[object].work[31] & 1)
            objects[object].life = 0;
        if (!object_destroyed[0] && !(objects[object].age & 31) && slRandom() <= 4095) {
            objects[object].angle.y = (s16)(objects[object].work[1] ^ 3) * 3640;
            slPushUnitMatrix();
            slLoadMatrix(&objects[objects[object].parent].matrix);
            slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
            rotate_matrix(objects[object].turn_order, &objects[object].angle);
            slTranslate(0, -0x100000, 0);
            angle = 0x1555;
            for (i = 0; i <= 5; i++) {
                slRotY((s16)angle);
                slPushMatrix();
                slTranslate(0x300000, 0, 0);
                slGetTranslate(&place);
                slGetMatrix(&matrix);
                angles_of_vector(&matrix, angles);
                new_shot(3, &place, 0x8014, angles[0], angles[1]);
                angle = 0x2AAA;
                slPopMatrix();
            }
            slPopMatrix();
            objects[object].work[1]++;
        }
        if (!objects[object].life) {
            objects[object].number = 0;
            objects[object].argument = 0x8008;
            objects[object].sprite_scale = 0x30000;
            explode_object(object);
        }
    }
}
