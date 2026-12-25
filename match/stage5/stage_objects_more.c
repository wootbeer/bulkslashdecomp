/* Stage objects more */
#include "stage.h"

typedef struct { u16 f0; } Of_strength;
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
extern AxesObject objects[];
extern u16 strength;
extern s32 slRandom(), scatter_object(), free_object_parts(), direction_to_angles(), check_map(), check_far_in_room(), angles_to_vector();
extern s32 angles_between();
extern void forget_object();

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
