/* Stage objects more */
#include "stage.h"

extern struct { s16 unknown_00[4]; FIXED position[3]; } player;
typedef struct {
    s16 flags, hit, matrix_flags, hit_by;
    u16 kind;
    s16 number;
    u8 damage_type, shape;
    u16 radius, height;
    s16 step;
    FIXED position[3], speed[3], offset[3], hit_from[3], scale[3];
    s16 middle[3];
    u16 turn_order;
    ANGLE angle[3];
    u8 parts, root;
    s8 before, after;
    u8 index, parent;
    s16 hidden;
    u16 model, frame;
    s16 sprite_flags;
    u16 color;
    ANGLE sprite_angle;
    FIXED sprite_scale;
    s16 life;
    u16 points, age, unknown_7A;
    s16 argument;
    u16 damage;
    Matrix matrix;
    s16 work[8]; u16 wait[24];
} AxesObject;
    s16 work[32];
extern AxesObject objects[];
extern u16 strength;
extern s32 slRandom(), scatter_object(), free_object_parts(), direction_to_angles(), check_map(), check_far_in_room(), angles_to_vector();
extern s32 angles_between(), turn_angle(), slPushUnitMatrix(), slPushMatrix(), slPopMatrix(), slCalcPoint(), rotate_matrix(), new_shot();
extern void forget_object(), slUnitTranslate(), slUnitMatrix(), slTranslate(), slInversMatrix(), put_on_ground_if_low();

void obj_spiked_disc(u8 object)
{
    FIXED place[3];
    ANGLE angles[2];
    u16 *wait;
    s32 acceleration;
    FIXED distance;
    s8 axis;

    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x7CC0;
        objects[object].hit_by |= -0x7F80;
        objects[object].turn_order = 13;
        objects[object].radius = 24;
        objects[object].life = 16;
        objects[object].damage = 256;
        objects[object].damage_type = 6;
        objects[object].points = 3;
        objects[object].model = 53;
        angles_between(objects[object].position, player.position, angles);
        objects[object].angle[1] = (angles[0] + 0x400) & -0x800;
        objects[object].angle[2] = 0;
        distance = slRandom();
        angles[0] = distance & -0x1000;
        objects[object].angle[1] += angles[0] >> 3;
        angles_to_vector(objects[object].angle[1], objects[object].angle[2], 0x100000, objects[object].speed);
    }
    wait = objects[object].wait;
    place[0] = objects[object].position[0];
    place[1] = objects[object].position[1];
    place[2] = objects[object].position[2];
    acceleration = (strength >> 1) + 0x5000;
    for (axis = 0; axis < 3; axis++) {
        if (!wait[axis]) {
            if (player.position[axis] > place[axis]) {
                if (objects[object].speed[axis] < 0xF0000)
                    objects[object].speed[axis] += acceleration;
            } else if (objects[object].speed[axis] > -0xF0000)
                objects[object].speed[axis] -= acceleration;
            distance = 0x100000;
            if (objects[object].speed[axis] < 0)
                distance = -distance;
            place[axis] += distance;
            if (check_map(place)) {
                wait[axis] = (slRandom() & 31) + 1;
                if (wait[axis] < 12)
                    wait[axis] = 2;
                if (objects[object].age > 256)
                    objects[object].life = 0;
            } else
                objects[object].position[axis] += objects[object].speed[axis];
            place[axis] -= distance;
        } else if (!(--wait[axis]))
            objects[object].speed[axis] = -objects[object].speed[axis];
    }
    direction_to_angles(objects[object].speed, angles);
    objects[object].angle[1] = angles[0];
    objects[object].angle[2] = angles[1] + 0x4000;
    objects[object].angle[0] += 0x1000;
    if ((s16)check_far_in_room(objects[object].position) < 0)
        free_object_parts(object);
    else if (!objects[object].life) {
        forget_object(object, 0);
        scatter_object(object);
    }
}

void obj_wall_crawler(u8 object)
{
    FIXED place[3];
    FIXED offset[3];
    ANGLE angles[3];
    s16 along, across, n, height;

    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x7EC0;
        objects[object].hit_by |= -0x7F80;
        objects[object].radius = 24;
        objects[object].life = 64;
        objects[object].damage = 256;
        objects[object].points = 20;
        objects[object].turn_order = 2;
        objects[object].model = 48;
        objects[object].offset[0] = 0xC0000;
        objects[object].offset[1] -= 0x100000;
        put_on_ground_if_low((s8)object);
        objects[object].position[1] = -0x80000;
        objects[object].work[16] = 0;
        objects[object].work[17] = 0;
        objects[object].work[18] = 0;
        objects[object].work[19] = 0;
        objects[object].work[20] = 0;
        objects[object].work[22] = 0;
        objects[object].work[23] = 0;
        n = objects[object].after;
        objects[n].radius = 32;
        objects[n].turn_order = 3;
        objects[n].model = 69;
        objects[n].position[0] = 0x100000;
        objects[n].position[1] = -0xC0000;
        objects[n].position[2] = 0;
        n = objects[object].angle[1];
        if (!(((u16)n >> 14) & 1)) {
            objects[object].turn_order = 4;
            objects[object].work[24] = 2;
            objects[object].work[25] = 0;
            objects[object].work[26] = 1;
        } else {
            objects[object].turn_order = 8;
            objects[object].work[24] = 0;
            objects[object].work[25] = 2;
            objects[object].work[26] = 3;
        }
        along = objects[object].work[24];
        objects[object].speed[along] = 0x80000;
        if (objects[object].angle[1] < 0)
            objects[object].speed[along] = -objects[object].speed[along];
        objects[object].work[4] = 0;
        objects[object].work[5] = 0;
    } else {
        slPushUnitMatrix();
        along = objects[object].work[24];
        across = objects[object].work[25];
        slTranslate(objects[object].position[0], objects[object].position[1], objects[object].position[2]);
        angles[along] = 0;
        angles[across] = objects[object].work[18];
        angles[1] = 0;
        rotate_matrix(9, angles);
        slCalcPoint(0, 0x100000, 0, place);
        objects[object].work[20] = check_map(place);
        if (!objects[object].work[16]) {
            n = 0x4000;
            offset[along] = 0xE0000;
            offset[across] = 0;
            if (objects[object].speed[along] < 0)
                offset[along] = -offset[along];
            slCalcPoint(offset[0], 0, offset[2], place);
            if (check_map(place)) {
                if (!objects[object].work[17])
                    objects[object].work[16] = n;
                objects[object].work[22] = 1;
            } else if (objects[object].work[20]) {
                slCalcPoint(offset[0], 0x100000, offset[2], place);
                if (!check_map(place)) {
                    if (!objects[object].work[17]) {
                        n = -n;
                        objects[object].work[16] = n;
                        objects[object].work[20] = 0;
                    }
                    objects[object].work[22] = 1;
                }
            }
            if (objects[object].work[16]) {
                if (offset[along] < 0)
                    objects[object].work[16] = -objects[object].work[16];
                if (!across)
                    objects[object].work[16] = -objects[object].work[16];
                if (n < 0) {
                    slPushMatrix();
                    slUnitTranslate(0);
                    slCalcPoint(offset[0], 0, offset[2], place);
                    objects[object].position[0] += place[0];
                    objects[object].position[1] += place[1];
                    objects[object].position[2] += place[2];
                    slPopMatrix();
                }
                if (place[0])
                    objects[object].position[0] = (objects[object].position[0] & -0x100000) + 0x80000;
                if (place[1])
                    objects[object].position[1] = (objects[object].position[1] & -0x100000) + 0x80000;
                if (place[2])
                    objects[object].position[2] = (objects[object].position[2] & -0x100000) + 0x80000;
                objects[object].work[18] += objects[object].work[16];
                objects[object].work[16] = (objects[object].work[16] >> 5) * abs(objects[object].speed[along] >> 16);
            }
        } else {
            objects[object].work[22] = 1;
            n = objects[object].work[18] - objects[object].angle[across];
            objects[object].angle[across] += objects[object].work[16];
            if (n >= 0) {
                if (n > objects[object].work[16])
                    n = 0;
            } else if (n < objects[object].work[16])
                n = 0;
            if (n) {
                objects[object].angle[across] = objects[object].work[18];
                objects[object].work[16] = 0;
            }
        }
        if (!(objects[object].work[22] | objects[object].work[23])) {
            place[0] = objects[object].speed[0];
            place[2] = objects[object].speed[2];
            slUnitTranslate(0);
            slCalcPoint(place[0], 0, place[2], place);
            objects[object].position[0] += place[0];
            objects[object].position[1] += place[1];
            objects[object].position[2] += place[2];
        }
        objects[object].work[22] = 0;
        objects[object].work[23] = 0;
        slUnitMatrix(0);
        slTranslate(objects[object].position[0], objects[object].position[1], objects[object].position[2]);
        rotate_matrix(objects[object].work[26], objects[object].angle);
        if (!(objects[object].age & 3)) {
            slCalcPoint(0, -0xC0000, 0, place);
            place[0] = player.position[0] - place[0];
            place[1] = player.position[1] - place[1];
            place[2] = player.position[2] - place[2];
            slPushMatrix();
            slUnitTranslate(0);
            slInversMatrix();
            slCalcPoint(place[0], place[1], place[2], offset);
            slPopMatrix();
            direction_to_angles(offset, angles);
            objects[object].work[2] = angles[0];
            objects[object].work[3] = angles[1];
        }
        n = objects[object].after;
        angles[0] = turn_angle(objects[object].angle[1], objects[object].work[2], 768);
        if (angles[0] != objects[object].angle[1])
            objects[object].angle[1] = angles[0];
        height = objects[n].angle[2];
        if (height != objects[object].work[3])
            if (height > objects[object].work[3]) {
                if (height > -0x800) {
                    objects[n].angle[2] -= 512;
                    if (objects[n].angle[2] < objects[object].work[3])
                        objects[n].angle[2] = objects[object].work[3];
                }
            } else if (objects[n].angle[2] < 0x3000) {
                objects[n].angle[2] += 512;
                if (objects[n].angle[2] > objects[object].work[3])
                    objects[n].angle[2] = objects[object].work[3];
            }
        if (!objects[object].work[5]) {
            if (!(objects[object].age & 7) && slRandom() < 0x2000)
                objects[object].work[5] = 8;
        } else {
            if (!(objects[object].work[5] & 1) && !objects[object].work[16]) {
                slTranslate(0x100000, -0xC0000, 0);
                angles[1] = objects[object].angle[1];
                angles[2] = objects[n].angle[2];
                rotate_matrix(7, angles);
                slCalcPoint(0x200000, 0, 0, place);
                slUnitTranslate(0);
                slCalcPoint(0x300000, 0, 0, offset);
                direction_to_angles(offset, angles);
                if (!(objects[object].hit & 256))
                    new_shot(0, place, 0x8014, angles[0], angles[1]);
                objects[object].work[4] = 16;
            }
            objects[object].work[5]--;
        }
        slPopMatrix();
        if (objects[object].work[4]) {
            objects[object].work[4] >>= 1;
            objects[objects[object].after].offset[0] = -(objects[object].work[4] << 17);
            objects[objects[object].after].offset[1] = -(objects[object].work[4] >> 1 << 16);
        }
        if ((s16)check_far_in_room(objects[object].position) < 0)
            free_object_parts(object);
        else if (!objects[object].life) {
            forget_object(object, 0);
            scatter_object(object);
        }
    }
}
