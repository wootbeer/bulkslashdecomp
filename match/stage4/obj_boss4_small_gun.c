/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 __ashrsi3();
extern Object objects[112];
extern Player player;
extern s8 object_destroyed[];
extern s32 boss4_gun_raise(), check_far(), explode_object(), free_object_parts(), new_shot(), rotate_matrix();
extern s32 slCalcPoint(), slInnerProduct(), slPopMatrix(), slPushUnitMatrix(), slRandom();
extern void slLoadMatrix(), slTranslate(), slUnitTranslate();
void obj_boss4_small_gun(s8 object)
{
    s32 value;
    s16 unused[2];
    Vector place, to_player, up;

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8040;
        objects[object].matrix_flags |= 1;
        objects[object].hit_by |= 0x8880;
        objects[object].shape = 0;
        objects[object].radius = 24;
        objects[object].turn_order = 4;
        objects[object].model = 130;
        objects[object].points = 10;
        objects[object].life = 16;
        boss4_gun_raise(object, -0x130000);
    } else {
        if (check_far(&objects[object].matrix.place) < 0)
            free_object_parts(object);
        value = objects[(s8)objects[object].argument].work[16];
        if (value >> objects[object].work[31] & 1)
            objects[object].life = 0;
        if (!object_destroyed[0]) {
            if (!(objects[object].age & 7) && slRandom() <= 0x1FFF) {
                slPushUnitMatrix();
                slLoadMatrix(&objects[objects[object].parent].matrix);
                slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                rotate_matrix(objects[object].turn_order, &objects[object].angle);
                slCalcPoint(0, -0x110000, 0, &place);
                slUnitTranslate(0);
                slCalcPoint(0, -0x10000, 0, &up);
                to_player.x = player.position.x - place.x;
                to_player.y = player.position.y - place.y;
                to_player.z = player.position.z - place.z;
                if (slInnerProduct(&to_player, &up) >= 0)
                    new_shot(0, &place, 24, 0, 0);
                slPopMatrix();
            }
        }
        objects[object].angle.y += 512;
        if (!objects[object].life) {
            objects[object].number = 0;
            objects[object].argument = 0x8008;
            objects[object].sprite_scale = 0x30000;
            explode_object(object);
        }
    }
}
