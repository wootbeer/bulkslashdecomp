/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void slTranslate();
extern s32 abs(), check_map(), rotate_matrix(), slCalcPoint(), slCos(), slDivFX(), slPopMatrix(), slPushUnitMatrix(), slSin();
extern Object objects[112];
void obj_drone_laser(s8 object)
{
    s16 beam;
    FIXED length;
    s16 i;
    Vector place;

    beam = objects[object].after;
    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8000;
        objects[object].shape = 0;
        objects[object].radius = 1024;
        objects[object].turn_order = 7;
        objects[object].model = 66;
        objects[object].life = -1;
        objects[object].angle.z = -0x3000;
        objects[object].work[0] = 0;
        objects[object].work[1] = objects[object].angle.y;
        objects[beam].flags |= 128;
        objects[beam].matrix_flags |= 0x8080;
        objects[beam].hit_by |= 128;
        objects[beam].shape = 0;
        objects[beam].radius = 16;
        objects[beam].model = 898;
        objects[beam].color = 1232;
        objects[beam].sprite_flags = 512;
        objects[beam].sprite_scale = 0x20000;
        objects[beam].damage = 256;
        objects[beam].damage_type = 1;
    } else {
        objects[object].hit |= 1;
        objects[object].angle.y = objects[object].work[1] + (slSin(objects[object].work[0]) << 13 >> 16);
        objects[object].work[0] += 2048;
        if (!objects[object].work[0])
            objects[object].step++;
        length = slDivFX(slCos((s16)(objects[object].angle.z - 0x4000)), objects[object].position.y);
        length = abs(length);
        slPushUnitMatrix();
        slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
        rotate_matrix(objects[object].turn_order, &objects[object].angle);
        for (i = 0; i < length >> 16; i += 16) {
            slCalcPoint((i << 16), 0, 0, &place);
            if (check_map(&place)) {
                length = i << 16;
                break;
            }
        }
        slPopMatrix();
        objects[object].scale.x = slDivFX(0x80000, length);
        slPushUnitMatrix();
        slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
        rotate_matrix(objects[object].turn_order, &objects[object].angle);
        slCalcPoint(length, 0, 0, &objects[beam].position);
        slPopMatrix();
        objects[beam].sprite_flags ^= 1;
        objects[beam].sprite_scale ^= 0x8000;
    }
}



