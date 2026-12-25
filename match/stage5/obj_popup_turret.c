/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 turn_angle();
extern s32 slTranslate();
extern s32 slRandom();
extern s32 slPushUnitMatrix();
extern s32 slPushMatrix();
extern s32 slPopMatrix();
extern s32 slGetTranslate();
extern s32 scatter_object();
extern s32 rotate_matrix();
extern void put_on_ground_if_low();
extern s32 new_shot();
extern s32 new_object();
extern s32 get_angles_to_player();
extern s32 free_object_parts();
extern void forget_object();
extern s32 distance_to_player();
extern s32 check_far_in_room();
extern Object objects[112];
typedef struct { s16 parent, turn_order; s16 model; s16 x, y, z; s16 hidden; } PopupPart;
void obj_popup_turret(u8 object)
{
    PopupPart parts[6] = {
        { 0, 0, 55, 0, 0, 0, 0 },
        { 0, 7, 56, 0, -16, 0, 1 },
        { 1, 0, 57, 16, 0, -26, 0 },
        { 1, 0, 59, 16, 0, 26, 0 },
        { 2, 1, 58, -40, 0, 0, 1 },
        { 3, 1, 60, -40, 0, 0, 1 }
    };
    s16 muzzles[3][2] = { { -15, 10 }, { 15, 10 }, { 0, -20 } };
    Vector place;
    ANGLE angles[2];
    s16 part, i, muzzle, height;

    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x7EA0;
        objects[object].hit_by |= -0x7F80;
        objects[object].radius = 44;
        objects[object].life = 512;
        objects[object].offset.y = 0x100000;
        objects[object].points = 100;
        put_on_ground_if_low((s8)object);
        objects[object].position.y -= 0x200000;
        part = object;
        for (i = 0; i < objects[object].parts; i++) {
            objects[part].flags |= 64;
            objects[part].parent = parts[i].parent;
            objects[part].turn_order = parts[i].turn_order;
            objects[part].model = parts[i].model;
            if (i) {
                objects[part].position.x = parts[i].x << 16;
                objects[part].position.y = parts[i].y << 16;
                objects[part].position.z = parts[i].z << 16;
                objects[part].hidden = parts[i].hidden;
                objects[part].radius = 64;
                (objects[object].work + i)[8] = part;
            }
            part = objects[part].after;
        }
        part = objects[object].after;
        objects[part].angle.y = objects[part].work[2] = objects[object].angle.y;
        objects[object].work[18] = (objects[object].argument & 255) << 4;
        if (!objects[object].work[18])
            objects[object].work[18] = 512;
    }
    switch (objects[object].step) {
    case 0:
        if (!(objects[object].age & 3) && distance_to_player(&objects[object].position) < objects[object].work[18] << 16) {
            objects[object].step++;
            objects[object].age = 0;
            objects[object].work[16] = 0;
            part = object;
            for (i = 0; i < objects[object].parts; i++) {
                objects[part].hidden = 0;
                part = objects[part].after;
            }
            part = objects[object].work[12];
            objects[part].angle.x = 0;
            part = objects[object].work[13];
            objects[part].angle.x = 0;
        }
        break;
    case 1:
        part = objects[object].work[10];
        i = objects[object].work[11];
        objects[part].position.z -= 0x4A000;
        objects[i].position.z += 0x4A000;
        objects[part].position.y -= 0x30000;
        objects[i].position.y -= 0x30000;
        part = objects[object].work[12];
        i = objects[object].work[13];
        objects[part].position.x += 0xA0000;
        objects[i].position.x += 0xA0000;
        if (objects[object].age > 3) {
            objects[object].step++;
            objects[object].age = 0;
            objects[object].unknown_7A = 0;
            objects[object].radius = 56;
        }
        break;
    case 2:
        if ((objects[object].age & 31) > 13) {
            slPushUnitMatrix();
            part = objects[object].work[9];
            slTranslate(objects[object].position.x, objects[object].position.y + objects[part].position.y, objects[object].position.z);
            rotate_matrix(7, &objects[part].angle);
            angles[1] = slRandom();
            angles[0] = (angles[1] & 0x1FF) - 0x100;
            angles[1] = ((angles[1] >> 2) & 0x1FF) - 0x100;
            muzzle = objects[object].unknown_7A;
            slPushMatrix();
            slTranslate(objects[objects[object].work[10]].position.x + 0x480000,
                        (muzzles[muzzle][0] << 16) + objects[objects[object].work[10]].position.y,
                        objects[objects[object].work[10]].position.z + (muzzles[muzzle][1] << 16));
            slGetTranslate(&place);
            new_shot(0, &place, 0x8018, objects[part].angle.y + angles[0], objects[part].angle.z + angles[1]);
            slPopMatrix();
            slPushMatrix();
            slTranslate(objects[objects[object].work[11]].position.x + 0x480000,
                        (muzzles[muzzle][0] << 16) + objects[objects[object].work[11]].position.y,
                        objects[objects[object].work[11]].position.z - (muzzles[muzzle][1] << 16));
            slGetTranslate(&place);
            new_shot(0, &place, 0x8018, objects[part].angle.y - angles[0], objects[part].angle.z + angles[1]);
            slPopMatrix();
            slPopMatrix();
            if (++objects[object].unknown_7A > 2)
                objects[object].unknown_7A = 0;
            if (objects[object].age & 1)
                objects[object].work[16] = 16;
        } else if (!(objects[object].age & 63)) {
            slPushUnitMatrix();
            part = objects[object].work[9];
            slTranslate(objects[object].position.x, objects[object].position.y + objects[part].position.y, objects[object].position.z);
            rotate_matrix(7, &objects[part].angle);
            slTranslate(0x200000, 0, 0);
            slGetTranslate(&place);
            new_shot(0, &place, 0x8114, objects[part].angle.y, objects[part].angle.z);
            slTranslate(0, 0xA0000, -0xA0000);
            slGetTranslate(&place);
            new_shot(0, &place, 0x8114, objects[part].angle.y, objects[part].angle.z);
            slTranslate(0, 0, 0x140000);
            slGetTranslate(&place);
            new_shot(0, &place, 0x8114, objects[part].angle.y, objects[part].angle.z);
            slPopMatrix();
        }
        if (objects[object].age > 128) {
            if (distance_to_player(&objects[object].position) > objects[object].work[18] << 16) {
                objects[object].step++;
                objects[object].radius = 44;
            }
            objects[object].age = 0;
        }
        break;
    case 3:
        part = objects[object].work[10];
        i = objects[object].work[11];
        objects[part].position.z += 0x25000;
        objects[i].position.z -= 0x25000;
        objects[part].position.y += 0x18000;
        objects[i].position.y += 0x18000;
        part = objects[object].work[12];
        i = objects[object].work[13];
        objects[part].position.x -= 0x50000;
        objects[i].position.x -= 0x50000;
        if (objects[object].age > 7) {
            objects[object].step = 0;
            objects[object].age = 0;
            part = objects[object].work[9];
            objects[part].hidden = 1;
            part = objects[object].work[12];
            objects[part].hidden = 1;
            part = objects[object].work[13];
            objects[part].hidden = 1;
        }
        break;
    }
    if (objects[object].step > 1) {
        part = objects[object].work[10];
        objects[part].offset.x = -objects[object].work[16] << 16;
        part = objects[object].work[11];
        objects[part].offset.x = -objects[object].work[16] << 16;
        objects[object].work[16] >>= 1;
        part = objects[object].work[12];
        objects[part].offset.x = -objects[object].work[16] << 16;
        part = objects[object].work[13];
        objects[part].offset.x = -objects[object].work[16] << 16;
    }
    part = objects[object].work[9];
    if (!(objects[object].age & 3)) {
        get_angles_to_player(&objects[object].position, angles);
        if (objects[object].step < 1 || objects[object].step > 2)
            angles[1] = 0;
        else
            objects[part].work[2] = angles[0];
        objects[part].work[3] = angles[1];
    }
    angles[0] = turn_angle(objects[part].angle.y, objects[part].work[2], 512);
    if (angles[0] != objects[part].angle.y)
        objects[part].angle.y = angles[0];
    height = objects[part].angle.z;
    if (height != objects[part].work[3]) {
        if (height > objects[part].work[3]) {
            if (height > -0x2000) {
                objects[part].angle.z -= 512;
                if (objects[part].angle.z < objects[part].work[3])
                    objects[part].angle.z = objects[part].work[3];
            }
        } else if (objects[part].angle.z < 0x3800) {
            objects[part].angle.z += 512;
            if (objects[part].angle.z > objects[part].work[3])
                objects[part].angle.z = objects[part].work[3];
        }
    }
    if ((s16)check_far_in_room(&objects[object].position) < 0)
        free_object_parts(object);
    else if (!objects[object].life) {
        forget_object(object, 0);
        objects[object].argument = 128;
        scatter_object(object);
        objects[object].position.y = -0x180000;
        new_object(24, &objects[object].position, 3, 0);
        free_object_parts(object);
    }
}


