/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void aim_at_ship_or_player(), slLoadTranslate(), slRotY(), slRotZ();
extern s32 angles_between(), check_far(), explode_object(), free_object_parts(), new_shot(), put_on_ground(), scatter_object(), slCalcPoint(), slPopMatrix(), slPushUnitMatrix(), slRandom(), turn_angle(), turn_angle_limited();
extern Object objects[112];
extern u16 strength;
void obj_twin_cannon(s8 object)
{
    s32 i;
    s8 part;
    s16 angles[2];
    Vector place;
    s16 parts[3][6] = { { 0, 76, 0, 0, 0, 2 }, { 0, 77, 29, 0, 0, 3 }, { 1, 78, 66 } };

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8160;
        objects[object].hit_by |= 0x8080;
        put_on_ground(object);
        objects[object].position.y -= 0x420000;
        objects[object].shape = 0;
        objects[object].radius = 80;
        i = 0;
        part = object;
        do {
            objects[part].flags |= 64;
            objects[part].parent = parts[i][0];
            objects[part].model = parts[i][1];
            if (i) {
                objects[part].position.x = parts[i][2] << 16;
                objects[part].position.y = parts[i][3] << 16;
                objects[part].position.z = parts[i][4] << 16;
            }
            objects[part].turn_order = parts[i][5];
            i++;
            part = objects[part].after;
        } while (part >= 0);
        objects[object].life = 128;
        objects[object].points = 100;
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        if (!objects[object].work[1]) {
            aim_at_ship_or_player(&objects[object].position, &place);
            angles_between(&objects[object].position, &place, angles);
            objects[object].work[2] = angles[0];
            objects[object].work[3] = angles[1];
            part = objects[object].after;
            objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], 512);
            objects[part].angle.z = turn_angle_limited(objects[part].angle.z, objects[object].work[3], 512, 0x2000);
        } else {
            part = objects[object].after;
            objects[part].position.x = 0x1D0000 - objects[object].work[1] * 0x20000;
            part = objects[part].after;
            objects[part].position.x = 0x420000 - objects[object].work[1] * 0x40000;
            objects[object].work[1]--;
        }
        if (!(objects[object].age & 7) && slRandom() < (strength >> 2) + 0x1000) {
            part = objects[object].after;
            slPushUnitMatrix();
            slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
            slRotY((s16)-objects[object].angle.y);
            slRotZ((s16)-objects[part].angle.z);
            slCalcPoint(0x900000, 0, -0x140000, &place);
            new_shot(3, &place, 0x8018, objects[object].angle.y, objects[part].angle.z);
            slCalcPoint(0x900000, 0, 0x140000, &place);
            new_shot(3, &place, 0x8018, objects[object].angle.y, objects[part].angle.z);
            slPopMatrix();
            objects[object].work[1] = 8;
        }
        if (!objects[object].life) {
            objects[object].number = 0;
            objects[object].work[14] = 2;
            objects[object].matrix.place.y += 0x280000;
            if (objects[object].hit < 0)
                objects[object].argument = 128;
            else
                objects[object].argument = 0;
            part = objects[object].after;
            objects[object].after = -1;
            explode_object(object);
            i = part;
            do {
                objects[i].argument = 0;
                i = objects[i].after;
            } while (i >= 0);
            scatter_object(part);
        }
    }
}



