/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 direction_to_angles();
extern Object objects[112];
extern Player player;
extern u8 wall_gun_parts[];
extern s32 angles_of_vector();
extern s32 check_far_inside();
extern s32 free_object_parts();
extern void memcpy();
extern s32 new_shot();
extern s32 put_on_ground();
extern s32 put_on_wall();
extern s32 rotate_matrix();
extern s32 scatter_object();
extern s32 slCalcPoint();
extern void slInversMatrix();
extern void slLoadMatrix();
extern s32 slPopMatrix();
extern s32 slPushUnitMatrix();
extern s32 slRandom();
typedef struct { s16 parent, turn_order, model; s16 x, y, z; s16 offset_x, offset_y, offset_z; } WallGunPart;

extern s32 turn_angle();
void obj_wall_gun(u8 object)
{
    s16 part, i;
    WallGunPart parts[2] = {
        { 0, 7, 78, 0, 0, 0, 0, -5, 0 },
        { 0, 7, 79, 0, -21, 0, 0, 0, 0 }
    };
    Matrix unused;
    Vector muzzle, way;
    ANGLE angles[2];

    if (objects[object].flags >= 0) {
        objects[object].flags |= 0x8160;
        objects[object].hit_by |= 0x8080;
        objects[object].radius = 28;
        objects[object].life = 64;
        objects[object].points = 10;
        if (put_on_wall(object))
            objects[object].angle.z = -0x4000;
        else
            put_on_ground(object);
        part = object;
        for (i = 0; i < 2; i++) {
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
    if (!objects[object].work[16]) {
        if (!(objects[object].age & 3)) {
            muzzle.x = player.position.x - objects[part].matrix.place.x;
            muzzle.y = player.position.y - objects[part].matrix.place.y;
            muzzle.z = player.position.z - objects[part].matrix.place.z;
            slPushUnitMatrix();
            rotate_matrix(7, &objects[object].angle);
            slInversMatrix();
            slCalcPoint(muzzle.x, muzzle.y, muzzle.z, &way);
            slPopMatrix();
            direction_to_angles(&way, angles);
            if (angles[1] < -0x800)
                angles[1] = -0x800;
            objects[part].work[2] = angles[0];
            objects[part].work[3] = angles[1];
        }
        objects[part].angle.y = turn_angle(objects[part].angle.y, objects[part].work[2], 0x200);
        objects[part].angle.z = turn_angle(objects[part].angle.z, objects[part].work[3], 0x200);
        if (!(objects[object].age & 7) && slRandom() < 0x1000)
            objects[object].work[17] = 12;
    } else {
        objects[object].work[16]--;
        objects[part].offset.x = -objects[object].work[16] << 16;
    }
    if (objects[object].work[17]) {
        if (!(objects[object].work[17] & 3)) {
            slPushUnitMatrix();
            slLoadMatrix(&objects[part].matrix);
            slCalcPoint(0x300000, 0, 0, &muzzle);
            angles_of_vector(&objects[part].matrix, angles);
            if (!(objects[object].hit & 256))
                new_shot(0, &muzzle, 0x8114, angles[0], angles[1]);
            objects[object].work[16] = 8;
            slPopMatrix();
        }
        objects[object].work[17]--;
    }
    if (check_far_inside(&objects[object].position) < 0)
        free_object_parts(object);
    else if (!objects[object].life) {
        objects[object].number = 0;
        scatter_object(object);
    }
}

