/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Object objects[112];
extern Player player;
extern u8 dome_turret_parts[];
extern s32 check_far_in_room();
extern s32 direction_to_angles();
extern void forget_object();
extern s32 free_object_parts();
extern void memcpy();
extern s32 new_shot();
extern void put_on_ground_if_low();
extern s32 put_on_wall();
extern s32 rotate_matrix();
extern s32 scatter_object();
extern s32 slCalcPoint();
extern void slInversMatrix();
extern s32 slPopMatrix();
extern s32 slPushUnitMatrix();
extern s32 slRandom();
extern void slTranslate();
extern void slUnitTranslate();
extern s32 turn_angle();
typedef struct { s16 parent, turn_order; s16 model; s16 x, y, z; s16 offset_x, offset_y, offset_z; } TurretPart;
void obj_dome_turret(u8 object)
{
    TurretPart parts[3] = {
        { 0, 7, 50, 0, 0, 0, 0, -5, 0 },
        { 0, 2, 51, 0, -21, 0, 0, 0, 0 },
        { 1, 3, 52, 0, 0, 0, 16, 0, 0 }
    };
    Matrix unused;
    Vector place, direction;
    ANGLE angles[2];
    s16 part, i;
    s16 height;

    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x7EA0;
        objects[object].hit_by |= -0x7F80;
        objects[object].radius = 28;
        objects[object].life = 64;
        objects[object].points = 10;
        if (put_on_wall(object))
            objects[object].angle.z = -0x4000;
        else
            put_on_ground_if_low((s8)object);
        part = object;
        for (i = 0; i < 3; i++) {
            objects[part].flags |= 64;
            objects[part].parent = parts[i].parent;
            objects[part].turn_order = parts[i].turn_order;
            objects[part].model = parts[i].model;
            if (i) {
                objects[part].position.x = parts[i].x << 16;
                objects[part].position.y = parts[i].y << 16;
                objects[part].position.z = parts[i].z << 16;
            }
            objects[part].offset.x = parts[i].offset_x << 16;
            objects[part].offset.y = parts[i].offset_y << 16;
            objects[part].offset.z = parts[i].offset_z << 16;
            objects[part].height = 48;
            part = objects[part].after;
        }
        objects[object].work[16] = 0;
        objects[object].work[17] = 0;
    }
    part = objects[object].after;
    i = objects[part].after;
    if (!objects[object].work[16]) {
        if (!(objects[object].age & 3)) {
            place.x = player.position.x - objects[part].matrix.place.x;
            place.y = player.position.y - objects[part].matrix.place.y;
            place.z = player.position.z - objects[part].matrix.place.z;
            slPushUnitMatrix();
            rotate_matrix(7, &objects[object].angle);
            slInversMatrix();
            slCalcPoint(place.x, place.y, place.z, &direction);
            slPopMatrix();
            direction_to_angles(&direction, angles);
            objects[part].work[2] = angles[0];
            objects[part].work[3] = angles[1];
        }
        angles[0] = turn_angle(objects[part].angle.y, objects[part].work[2], 512);
        if (angles[0] != objects[part].angle.y)
            objects[part].angle.y = angles[0];
        height = objects[part].angle.z;
        if (height != objects[part].work[3]) {
            if (height > objects[part].work[3]) {
                if (height > -0x800) {
                    objects[part].angle.z -= 512;
                    if (objects[part].angle.z < objects[part].work[3])
                        objects[part].angle.z = objects[part].work[3];
                }
            } else if (objects[part].angle.z < 0x3000) {
                objects[part].angle.z += 512;
                if (objects[part].angle.z > objects[part].work[3])
                    objects[part].angle.z = objects[part].work[3];
            }
            objects[i].angle.z = objects[part].angle.z;
        }
        if (!((objects[object].age + object) & 7) && slRandom() < 0x1000)
            objects[object].work[17] = 12;
    } else {
        objects[object].work[16]--;
        objects[i].offset.x = (16 - objects[object].work[16]) << 16;
    }
    if (objects[object].work[17]) {
        if (!(objects[object].work[17] & 3) && !(objects[object].hit & 256)) {
            slPushUnitMatrix();
            slTranslate(objects[part].matrix.place.x, objects[part].matrix.place.y, objects[part].matrix.place.z);
            rotate_matrix(7, &objects[object].angle);
            rotate_matrix(7, &objects[part].angle);
            slCalcPoint(0x300000, 0, 0, &place);
            slUnitTranslate(0);
            slCalcPoint(0x100000, 0, 0, &direction);
            direction_to_angles(&direction, angles);
            new_shot(0, &place, 0x8114, angles[0], angles[1]);
            objects[object].work[16] = 8;
            slPopMatrix();
        }
        objects[object].work[17]--;
    }
    if ((s16)check_far_in_room(&objects[object].position) < 0)
        free_object_parts(object);
    else if (!objects[object].life) {
        forget_object(object, 0);
        scatter_object(object);
    }
}

