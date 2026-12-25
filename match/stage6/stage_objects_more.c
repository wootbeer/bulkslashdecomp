/* Stage objects more */
#include "stage.h"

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
    s16 work[32];
} AxesObject;
    s16 work[8]; u16 wait[24];
extern AxesObject objects[];
extern Player player;
extern s32 turn_angle(), slRandom(), slPushUnitMatrix(), slPopMatrix(), slMulFX(), slCalcPoint(), scatter_object(), rotate_matrix();
extern s32 put_on_ground(), new_shot(), new_object(), get_angles_to_player(), free_object_parts(), distance_to_player(), direction_to_angles();
extern s32 check_map(), check_far(), angles_to_vector();
extern void slLoadTranslate(), add_to_vector();

void obj_hover_bike(u8 object)
{
    ANGLE angles[2];
    FIXED direction[3];
    s32 value, kind;
    FIXED push, share;
    s16 i;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7EA0;
        objects[object].hit_by |= -0x7F80;
        put_on_ground(object);
        objects[object].position[1] -= 0x1C0000;
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].height = 96;
        objects[object].turn_order = 6;
        objects[object].model = 67;
        objects[object].points = 30;
        objects[object].life = 32;
        get_angles_to_player(objects[object].position, angles);
        objects[object].angle[1] = (angles[0] + 0x800) & -0x1000;
        objects[object].work[2] = objects[object].angle[1];
        angles_to_vector(objects[object].angle[1], 0, 0x180000, objects[object].speed);
        objects[object].work[0] = 0x800;
        objects[object].age = object & 1;
        return;
    }
    if (objects[object].work[31]) {
        objects[object].work[0] = 0x4000;
        if (objects[object].age > 31) {
            objects[object].argument = 0;
            scatter_object(object);
            return;
        }
    }
    if (objects[object].work[0]) {
        if (!objects[object].work[31]) {
            get_angles_to_player(objects[object].position, &objects[object].work[2]);
            objects[object].work[2] += objects[object].work[4];
        }
        value = (s16)(objects[object].work[0] - 256);
        if (!value)
            if (abs(objects[object].work[2] - objects[object].angle[1]) < 0x1000 && !(objects[object].hit & 256)) {
                slPushUnitMatrix();
                slLoadTranslate(objects[object].position[0], objects[object].position[1], objects[object].position[2]);
                rotate_matrix(6, objects[object].angle);
                slCalcPoint(0x380000, -0x80000, 0, direction);
                angles[0] = objects[object].angle[1];
                angles[1] = objects[object].angle[2];
                new_shot(0, direction, 0x8018, angles[0], angles[1]);
                new_shot(0, direction, 0x8018, angles[0] + 0x1000, angles[1]);
                new_shot(0, direction, 0x8018, angles[0] - 0x1000, angles[1]);
                slPopMatrix();
            }
    } else {
        value = 0;
        if (objects[object].age & 7 && objects[object].age < 512 && distance_to_player(objects[object].position) > 0x1800000) {
            value = 0x2800;
            objects[object].work[4] = slRandom() - 0x8000 >> 3;
            if (objects[object].work[4] >= 0)
                objects[object].work[4] += 0x1000;
            else
                objects[object].work[4] -= 0x1000;
        }
    }
    if (objects[object].angle[1] != objects[object].work[2])
        objects[object].angle[1] = turn_angle(objects[object].angle[1], objects[object].work[2], 768);
    angles_to_vector(objects[object].angle[1], 0, 0x180000, direction);
    direction[0] >>= 3;
    direction[1] >>= 3;
    direction[2] >>= 3;
    share = objects[object].work[0];
    share <<= 3;
    if (share > 0xE000)
        share = 0xE000;
    for (i = 0; i < 3; i++) {
        push = slMulFX(objects[object].speed[i] >> 3, share);
        direction[i] = slMulFX(direction[i], 0x10000 - share) + push;
        objects[object].speed[i] = (objects[object].speed[i] * 7 >> 3) + direction[i];
    }
    add_to_vector(objects[object].position, objects[object].speed);
    objects[object].work[0] = value;
    direction_to_angles(objects[object].speed, angles);
    angles[0] -= objects[object].angle[1];
    if (angles[0] >= 0) {
        if (angles[0] > 0x6000)
            angles[0] = 0x6000;
    } else if (angles[0] < -0x6000)
        angles[0] = -0x6000;
    objects[object].angle[0] = -angles[0] >> 1;
    if (objects[object].age & 1 && !(objects[object].hit & 256)) {
        direction[0] = objects[object].position[0];
        direction[1] = 0;
        direction[2] = objects[object].position[2];
        kind = 0x800;
        if (objects[object].work[0] > 0x1000)
            kind = 0x802;
        i = new_object(39, direction, kind, 0);
        if (i >= 0) {
            objects[i].angle[1] = objects[object].angle[1] - 0x8000;
            if (kind)
                objects[i].angle[1] += objects[object].angle[0];
        }
    }
    if (!objects[object].work[31])
        if (objects[object].life) {
            if (check_map(objects[object].position)) {
                objects[object].argument = 0;
                scatter_object(object);
                return;
            }
        } else {
            objects[object].work[31] = 1;
            objects[object].work[2] = objects[object].angle[1] + ((objects[object].age & 1) + 0x7FFF);
            objects[object].age = 0;
        }
    if (check_far(objects[object].position) < 0)
        free_object_parts(object);
}

void obj_fighter(u8 object)
{
    ANGLE angles[2];
    FIXED direction[3];
    s32 value, share;
    FIXED push;
    s16 i;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7CA0;
        objects[object].hit_by |= -0x7F80;
        objects[object].shape = 1;
        objects[object].radius = 48;
        objects[object].height = 16;
        objects[object].turn_order = 13;
        objects[object].model = 68;
        objects[object].points = 20;
        objects[object].life = 32;
        objects[object].work[2] = objects[object].angle[1];
        angles_to_vector(objects[object].angle[1], 0, 0x180000, objects[object].speed);
        objects[object].work[0] = 1024;
        objects[object].age = object & 1;
        return;
    }
    if (objects[object].work[0]) {
        get_angles_to_player(objects[object].position, &objects[object].work[2]);
        angles[0] = objects[object].work[2];
        objects[object].work[2] += objects[object].work[4];
        objects[object].work[8] = 0;
        if (player.position.y > -0x12C0000 && objects[object].work[3] < 0) {
            objects[object].work[3] = 0;
            objects[object].work[8] = 1;
        }
        value = (s16)(objects[object].work[0] - 256);
        if (!value) {
            if (abs((s16)(angles[0] - objects[object].angle[1])) < 0x1800)
                if (!objects[object].work[8])
                    objects[object].work[1] = 8;
                else
                    objects[object].work[9] = 1;
            objects[object].work[6] = 16;
        }
    } else {
        value = 0;
        if (objects[object].age < 128) {
            if (objects[object].age & 7 && distance_to_player(objects[object].position) > 0x3000000) {
                value = 0x2800;
                objects[object].work[4] = slRandom() - 0x8000 >> 2;
            }
        } else
            objects[object].angle[2] = 0;
    }
    if (objects[object].position[1] > -0x2000000 && objects[object].work[3] < 0)
        objects[object].work[3] = 0;
    if (objects[object].angle[1] != objects[object].work[2] || objects[object].angle[2] != objects[object].work[3]) {
        objects[object].angle[1] = turn_angle(objects[object].angle[1], objects[object].work[2], 768);
        objects[object].angle[2] = turn_angle(objects[object].angle[2], objects[object].work[3], 512);
    }
    angles_to_vector(objects[object].angle[1], objects[object].angle[2], 0x180000, direction);
    direction[0] >>= 3;
    direction[1] >>= 3;
    direction[2] >>= 3;
    share = objects[object].work[0] << 3;
    if (share > 0xE000)
        share = 0xE000;
    for (i = 0; i < 3; i++) {
        push = slMulFX(objects[object].speed[i] >> 3, share);
        direction[i] = slMulFX(direction[i], 0x10000 - share) + push;
        objects[object].speed[i] = (objects[object].speed[i] * 7 >> 3) + direction[i];
    }
    add_to_vector(objects[object].position, objects[object].speed);
    objects[object].work[0] = value;
    if (!objects[object].work[1]) {
        direction_to_angles(objects[object].speed, angles);
        angles[0] -= objects[object].angle[1];
        if (angles[0] >= 0) {
            if (angles[0] > 0x5000)
                angles[0] = 0x5000;
        } else if (angles[0] < -0x5000)
            angles[0] = -0x5000;
        objects[object].angle[0] = -(angles[0] * 3) >> 2;
    } else {
        objects[object].angle[0] += 0x1000;
        if (objects[object].age & 1) {
            if (!(objects[object].hit & 256)) {
                slPushUnitMatrix();
                slLoadTranslate(objects[object].position[0], objects[object].position[1], objects[object].position[2]);
                rotate_matrix(objects[object].turn_order, objects[object].angle);
                angles[0] = objects[object].angle[1];
                angles[1] = objects[object].angle[2];
                slCalcPoint(0x380000, 0, 0x200000, direction);
                new_shot(0, direction, 0x8020, angles[0], angles[1]);
                slCalcPoint(0x380000, 0, -0x200000, direction);
                new_shot(0, direction, 0x8020, angles[0], angles[1]);
                slPopMatrix();
            }
            objects[object].work[1]--;
        }
    }
    if (objects[object].work[6])
        objects[object].work[6]--;
    if (objects[object].work[9] && !(objects[object].age & 7)) {
        new_shot(2, objects[object].position, 0, objects[object].angle[1], angles[1]);
        objects[object].work[9]--;
    }
    if (check_map(objects[object].position))
        objects[object].life = 0;
    if (!objects[object].work[31] && !objects[object].life) {
        objects[object].argument = 0;
        scatter_object(object);
    } else if (check_far(objects[object].position) < 0)
        free_object_parts(object);
}
