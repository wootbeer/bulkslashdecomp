/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Object objects[112];
extern s32 angles_of_vector(), new_object();
extern void boss4_part_place();
s32 boss4_part_falls(s8 object)
{
    s8 i, effect;
    Vector place;
    s16 angles[2];

    if (objects[object].work[28]) {
        if (!(objects[object].work[30] & 1)) {
            boss4_part_place(object, &place);
            effect = new_object(15, &place, 0xB000, 1);
            if (effect >= 0)
                objects[effect].sprite_scale = 0x80000;
        }
        objects[object].position.y += objects[object].speed.y;
        objects[object].speed.y += 0x10000;
        if (objects[object].angle.z > -0x4000) {
            objects[object].angle.z -= objects[object].work[29];
            if (objects[object].work[29] <= 511)
                objects[object].work[29] += 16;
        }
        objects[object].work[30]--;
        if (!objects[object].work[30]) {
            objects[object].hidden = -1;
            for (i = 0; i <= 7; i++) {
                effect = new_object(15, &objects[object].matrix.place, 0x8006, 1);
                if (effect >= 0) {
                    objects[effect].sprite_scale = 0x80000;
                    objects[effect].work[3] = 128;
                    objects[effect].work[4] = 128;
                    objects[effect].work[5] = 128;
                    objects[effect].work[11] = 128;
                    objects[effect].work[12] = 128;
                    objects[effect].work[13] = 128;
                }
            }
            return 1;
        }
        return 0;
    }
    objects[object].matrix_flags |= 0x8080;
    objects[object].position.x = objects[object].matrix.place.x;
    objects[object].position.y = objects[object].matrix.place.y;
    objects[object].position.z = objects[object].matrix.place.z;
    angles_of_vector(&objects[object].matrix, angles);
    objects[object].turn_order = 7;
    objects[object].angle.y = angles[0];
    objects[object].angle.z = angles[1];
    objects[object].middle.x = objects[object].middle.y = objects[object].middle.z = 0;
    objects[object].speed.y = -0x20000;
    objects[object].work[28]++;
    objects[object].work[29] = 0;
    objects[object].work[30] = 32;
    boss4_part_place(object, &place);
    for (i = 0; i <= 3; i++) {
        effect = new_object(15, &place, 0xA002, 1);
        if (effect >= 0) {
            objects[effect].sprite_scale = 0x80000;
            objects[effect].work[3] = 256;
            objects[effect].work[4] = 256;
            objects[effect].work[5] = 256;
        }
    }
    return 0;
}



