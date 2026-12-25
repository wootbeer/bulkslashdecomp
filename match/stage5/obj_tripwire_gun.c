/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void slTranslate();
extern s32 slSquartFX();
extern s32 slRandom();
extern s32 slPushUnitMatrix();
extern s32 slPopMatrix();
extern s32 slMulFX();
extern s32 slCalcPoint();
extern s32 scatter_object();
extern s32 rotate_matrix();
extern s32 put_on_wall();
extern s32 new_shot();
extern s32 free_object_parts();
extern s32 free_later_parts();
extern void forget_object();
extern s32 distance_to_wall();
extern s32 check_far_in_room();
extern Player player;
extern Object objects[112];
#define ABS(x) ((x) >= 0 ? (x) : -(x))
void obj_tripwire_gun(u8 object)
{
    Vector place, wire;
    ANGLE spread[2];
    s32 distance, x;
    u8 part;

    part = objects[object].after;
    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x7EC0;
        objects[object].hit_by |= -0x7F80;
        put_on_wall(object);
        objects[object].turn_order = 2;
        objects[object].radius = 32;
        objects[object].life = 64;
        objects[object].points = 30;
        objects[object].model = 49;
        objects[part].model = 68;
        objects[part].position.x = 0xC0000;
        objects[part].position.y = 0x80000;
        objects[part].position.z = 0;
        place.x = objects[object].position.x;
        place.y = objects[object].position.y + objects[part].position.y;
        place.z = objects[object].position.z;
        distance = distance_to_wall(&place, objects[object].angle.y, 0);
        distance = (distance - objects[part].position.x) >> 1;
        objects[part].position.x += distance;
        objects[part].offset.x = -distance;
        objects[part].scale.x = distance >> 3;
        objects[part].radius = (u32)distance >> 16;
        objects[part].work[0] = objects[object].angle.y & 0x4000;
    } else {
        if (!objects[object].step) {
            if (objects[part].work[0]) {
                place.x = player.position.z;
                place.z = player.position.x;
                wire.x = objects[part].matrix.place.z;
                wire.z = objects[part].matrix.place.x;
            } else {
                place.x = player.position.x;
                place.z = player.position.z;
                wire.x = objects[part].matrix.place.x;
                wire.z = objects[part].matrix.place.z;
            }
            place.y = player.position.y;
            wire.y = objects[part].matrix.place.y;
            if (ABS((place.x - wire.x) >> 16) < objects[part].radius) {
                place.z -= wire.z;
                if (ABS(place.z) < 0x200000) {
                    place.y -= wire.y;
                    distance = slMulFX(place.z, place.z);
                    if (slSquartFX(slMulFX(place.y, place.y) + distance) < 0x200000) {
                        objects[object].step++;
                        objects[object].age = 0;
                    }
                }
            }
        } else {
            if (objects[object].age & 1 && (objects[object].age & 15) < 12 && !(objects[object].hit & 256)) {
                slPushUnitMatrix();
                slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                rotate_matrix(2, &objects[object].angle);
                spread[0] = (slRandom() & 0xFFF) - 0x800;
                spread[1] = (slRandom() & 0xFFF) - 0x800;
                slCalcPoint(0x280000, -0x80000, 0x100000, &place);
                new_shot(0, &place, 0x8020, objects[object].angle.y + spread[0], spread[1]);
                spread[0] = ~spread[0];
                spread[1] = ~spread[1];
                slCalcPoint(0x280000, -0x80000, -0x100000, &place);
                new_shot(0, &place, 0x8020, objects[object].angle.y + spread[0], spread[1]);
                slPopMatrix();
            }
            if (objects[object].age > 95)
                objects[object].step = 0;
        }
        objects[part].hidden = (objects[part].hidden + 1) & 1;
        if ((s16)check_far_in_room(&objects[object].position) < 0)
            free_object_parts(object);
        else if (!objects[object].life) {
            forget_object(object, 0);
            free_later_parts(object, 1);
            scatter_object(object);
        }
    }
}


