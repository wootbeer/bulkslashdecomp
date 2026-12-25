/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct { s16 flags, hit, matrix_flags, hit_by; u16 kind; s16 number; u8 damage_type, shape; u16 radius, height; s16 step; FIXED position[3], speed[3], offset[3], hit_from[3], scale[3]; s16 middle[3]; u16 turn_order; ANGLE angle[3]; u8 parts, root; s8 before, after; u8 index, parent; s16 hidden; u16 model, frame; s16 sprite_flags; u16 color; ANGLE sprite_angle; FIXED sprite_scale; s16 life; u16 points, age, unknown_7A; s16 argument; u16 damage; Matrix matrix; s16 work[16], home[3], work_13[5], far, work_19[7]; } AxesObject;
extern AxesObject objects[];
extern u16 strength;
extern s32 pshot_angles_between();
extern s32 turn_angle();
extern s32 get_angles_to_player();
extern s32 slRandom();
extern s32 distance_to_player();
extern s32 angles_to_vector();
extern s32 slMulFX();
extern s32 stop_at_walls();
extern void add_to_vector();
extern s32 free_later_parts();
extern s32 scatter_object();
void obj_boss_7_1_arm(u8 object)
{
    FIXED move[3], place[3];
    ANGLE angles[2];
    s16 part, axis, step, speed;
    s16 *home;
    s32 distance;

    part = objects[object].after;
    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x7D00;
        objects[part].flags |= 48;
        objects[object].hit_by |= -0x7F80;
        objects[part].hit_by |= -0x7F80;
        objects[object].life = -1;
        objects[part].life = -1;
        objects[object].shape = 2;
        objects[object].radius = 32;
        objects[object].height = 16;
        objects[part].radius = 16;
        objects[part].height = 64;
        objects[object].damage_type = objects[part].damage_type = 6;
        objects[object].turn_order = 7;
        objects[part].turn_order = 1;
        objects[object].model = 56;
        if (objects[object].argument & 1)
            objects[object].model = 57;
        objects[part].model = 60;
        objects[part].position[0] = 0x200000;
        objects[part].position[1] = objects[part].position[2] = 0;
        objects[part].offset[0] = -0x4E0000;
        objects[part].hidden = 1;
        objects[object].home[0] = (u32)objects[object].position[0] >> 16;
        objects[object].home[1] = (u32)objects[object].position[1] >> 16;
        objects[object].home[2] = (u32)objects[object].position[2] >> 16;
        objects[object].far = 0;
    }
    if (objects[object].work[1] >= 0) {
        objects[object].step = objects[object].work[1];
        objects[object].unknown_7A = 0;
        objects[object].work[1] = -1;
    }
    if (!objects[object].step) {
        if (!objects[object].unknown_7A) {
            objects[object].unknown_7A++;
            objects[object].age = 0;
            objects[part].hidden = 1;
        }
        home = objects[object].home;
        distance = 0;
        for (axis = 0; axis < 3; axis++) {
            place[axis] = *home << 16;
            move[axis] = (place[axis] - objects[object].position[axis]) >> 2;
            if (objects[object].far)
                move[axis] >>= 2;
            step = *home++ - ((u32)objects[object].position[axis] >> 16);
            distance += step * step;
        }
        objects[object].work[2] = objects[object].work[8];
        objects[object].work[3] = objects[object].work[9];
        objects[object].far = 0;
        if (distance > 0x4000) {
            pshot_angles_between(objects[object].position, place, &objects[object].work[2]);
            objects[object].far = 1;
        }
        if (objects[object].angle[1] != objects[object].work[2] || objects[object].angle[2] != objects[object].work[3]) {
            objects[object].angle[1] = turn_angle(objects[object].angle[1], objects[object].work[2], 768);
            objects[object].angle[2] = turn_angle(objects[object].angle[2], objects[object].work[3], 768);
        }
        speed = 2048;
    } else {
        if (!objects[object].unknown_7A) {
            objects[object].unknown_7A++;
            objects[object].age = 0;
            objects[part].hidden = 0;
        }
        if (objects[object].work[0]) {
            get_angles_to_player(objects[object].position, &objects[object].work[2]);
            angles[0] = objects[object].work[2];
            objects[object].work[2] += objects[object].work[4];
            speed = objects[object].work[0] - 512;
        } else {
            speed = 0;
            if (objects[object].age & 3 && slRandom() < 0x4000 && distance_to_player(objects[object].position) > 0x1800000) {
                speed = 0x2800 - (strength >> 4);
                objects[object].work[4] = 0;
            }
        }
        if (objects[object].angle[1] != objects[object].work[2] || objects[object].angle[2] != objects[object].work[3]) {
            distance = (strength >> 6) + 1024;
            objects[object].angle[1] = turn_angle(objects[object].angle[1], objects[object].work[2], distance);
            objects[object].angle[2] = turn_angle(objects[object].angle[2], objects[object].work[3], distance >> 1);
        }
        angles_to_vector(objects[object].angle[1], objects[object].angle[2], 0x180000, move);
    }
    distance = objects[object].work[0];
    distance <<= 3;
    if (distance > 0xE000)
        distance = 0xE000;
    for (axis = 0; axis < 3; axis++) {
        move[axis] >>= 3;
        move[axis] = slMulFX(objects[object].speed[axis] >> 3, distance) + slMulFX(move[axis], 0x10000 - distance);
        objects[object].speed[axis] = (objects[object].speed[axis] * 7 >> 3) + move[axis];
    }
    step = stop_at_walls(objects[object].position, objects[object].speed, 0x200000, 0);
    if (objects[object].step && step & 5)
        speed = 0x2800;
    add_to_vector(objects[object].position, objects[object].speed);
    objects[object].work[0] = speed;
    objects[part].scale[0] ^= 0x8000;
    objects[part].angle[0] += 0x1100;
    if (!objects[object].life) {
        objects[object].argument = 128;
        free_later_parts(object, 1);
        scatter_object(object);
    }
}


