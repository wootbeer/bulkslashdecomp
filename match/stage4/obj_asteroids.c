/* by itself: its declarations differ from the others' */
#include "stage.h"
extern u8 WORK_RAM_LOW[];
typedef struct { s16 flags, hit, matrix_flags, hit_by; u16 kind; s16 number; u8 damage_type, shape; u16 radius, height; s16 value; FIXED position[3], speed[3], offset[3], hit_from[3], scale[3]; s16 middle[3]; u16 turn_order; s16 angle[3]; u8 parts, root; s8 before, after; u8 index, parent; s16 hidden; u16 model, frame; s16 sprite_flags; u16 color; ANGLE sprite_angle; FIXED sprite_scale; s16 life; u16 points, age, unknown_7A; s16 argument; u16 damage; FIXED m[3][3], place[3]; s16 work[32]; } ObjectArrays;
extern void add_to_vector();
extern s32 angles_between(), angles_to_vector(), check_far(), check_map(), explode_object(), free_object_parts(), new_object(), slRandom();
extern ObjectArrays objects[112];
extern Player player;
extern u8 object_placed[];
void obj_asteroids(s8 object)
{
    s32 place[3];
    FIXED unused[4][3];
    s16 angles[2];
    s8 first, i;
    s32 value;

    if (objects[object].flags > 0) {
        if (objects[object].number)
            object_placed[objects[object].number] = objects[object].parts;
        first = object;
        do {
            objects[object].flags = objects[object].flags & ~4 | 0x8142;
            objects[object].hit_by |= 0x8080;
            objects[object].number = objects[first].number;
            objects[object].position[1] = player.position.y + 0x1000000;
            objects[object].position[0] += (slRandom() & 511) - 256 << 16;
            objects[object].position[1] -= (slRandom() & 511) << 16;
            objects[object].position[2] += (slRandom() & 511) - 256 << 16;
            objects[object].root = object;
            objects[object].before = -1;
            objects[object].index = 0;
            i = objects[object].after;
            objects[object].after = -1;
            objects[object].parts = 1;
            objects[object].shape = 0;
            objects[object].radius = 48;
            objects[object].turn_order = 7;
            objects[object].model = 78;
            objects[object].points = 10;
            objects[object].life = 16;
            objects[object].damage = 512;
            angles_between(objects[object].position, &player.position, angles);
            objects[object].angle[1] = angles[0] + 1024 & 0xF800;
            objects[object].angle[2] = angles[1] + 1024 & 0xF800;
            value = slRandom();
            angles[0] = (s16)(value & 0xF000) >> 4;
            objects[object].angle[1] += angles[0];
            angles[0] = value & 0xF00;
            objects[object].angle[2] += angles[0];
            angles_to_vector(objects[object].angle[1], objects[object].angle[2], slRandom() * 8 + 0x80000, objects[object].speed);
            value = slRandom();
            objects[object].work[2] = (s16)(value & 0xF000) >> 5;
            objects[object].work[3] = (value & 0xF00) >> 1;
            if (objects[object].work[3] & 0x400)
                objects[object].work[3] |= 0xF800;
            if (value & 0x8000)
                objects[object].model++;
            object = i;
        } while (object >= 0);
    } else {
        if (!objects[object].work[6]) {
            place[0] = objects[object].place[0];
            place[1] = objects[object].place[1];
            place[2] = objects[object].place[2];
            first = 0;
            for (i = 0; i <= 2; i++) {
                value = 0x200000;
                if (objects[object].speed[i] < 0)
                    value = -value;
                place[i] += value;
                if (check_map(place)) {
                    first = 1;
                    objects[object].speed[i] = -objects[object].speed[i];
                }
                place[i] -= value;
            }
            if (!first && check_map(place)) {
                first = 1;
                objects[object].speed[0] = -objects[object].speed[2];
                objects[object].speed[1] = -objects[object].speed[1];
                objects[object].speed[2] = -objects[object].speed[2];
            }
            if (first) {
                objects[object].life -= 6;
                if (objects[object].life <= 0) {
                    objects[object].life = 0;
                    objects[object].work[6] = 0x1000;
                } else
                    objects[object].work[6] = 2;
            }
        } else
            objects[object].work[6]--;
        add_to_vector(objects[object].position, objects[object].speed);
        if (check_far(objects[object].position) < 0)
            free_object_parts(object);
        if (!objects[object].work[15]) {
            if (!objects[object].life) {
                objects[object].age = 0xFFFF;
                objects[object].work[15] = 1;
                objects[object].speed[0] >>= 2;
                objects[object].speed[1] >>= 2;
                objects[object].speed[2] >>= 2;
            }
            objects[object].angle[1] += objects[object].work[2];
            objects[object].angle[2] += objects[object].work[3];
        } else if (!(objects[object].age & 7)) {
            if ((u16)objects[object].age < 24) {
                for (i = 0; i <= 2; i++) {
                    value = slRandom();
                    objects[object].speed[i] = (value - 0x8000) << 5;
                    value = 0x10000 - value;
                    place[i] = objects[object].position[i] - (value - 0x8000) * 256;
                }
                new_object(15, place, 0, 1);
            } else {
                objects[object].argument = 0;
                explode_object(object);
            }
        } else {
            for (i = 0; i <= 2; i++)
                objects[object].speed[i] -= objects[object].speed[i] >> 2;
        }
    }
}
