/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct { u16 f0; } Of_strength;
typedef struct { s32 x[3]; } Block12;
extern void add_to_vector(), get_player_position(), scatter_in_space(), slRotY(), slRotZ(), slTranslate(), subtract_from_vector();
extern s32 abs(), angles_between(), angles_to_vector(), check_far(), check_map(), free_object_parts(), new_shot(), rotate_matrix(), slCalcPoint(), slPopMatrix(), slPushUnitMatrix(), slRandom(), turn_angle();
typedef struct { s16 flags, hit, matrix_flags, hit_by; u16 kind; s16 number; u8 damage_type, shape; u16 radius, height; s16 step; FIXED position[3], speed[3], offset[3], hit_from[3], scale[3]; s16 middle[3]; u16 turn_order; s16 angle[3]; u8 parts, root; s8 before, after; u8 index, parent; s16 hidden; u16 model, frame; s16 sprite_flags; u16 color; ANGLE sprite_angle; FIXED sprite_scale; s16 life; u16 points, age, unknown_7A; s16 argument; u16 damage; FIXED m[3][3], place[3]; s16 work[32]; } ObjectArrays;
extern ObjectArrays objects[];
extern Player player;
extern u16 strength;
void obj_space_robot(s8 object)
{
    s32 value;
    s8 i;
    FIXED place[3];
    Matrix unused;
    s16 angles[2];

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8160;
        objects[object].hit_by |= 0x8080;
        objects[object].shape = 0;
        objects[object].radius = 24;
        objects[object].turn_order = 7;
        objects[object].model = 62;
        objects[object].points = 5;
        objects[object].life = 32;
        objects[object].work[6] = 0;
        objects[object].work[16] = 0;
        if (check_map(&objects[object].position)) {
            free_object_parts(object);
            return;
        }
    }
    switch (objects[object].step) {
    case 0:
        
        if (!(objects[object].age + object & 3)) {
            angles_to_vector(0x4000 - player.yaw, player.pitch + player.tilt, 0x1800000, place);
            add_to_vector(place, &player.position);
            subtract_from_vector(place, &objects[object].position);
            slPushUnitMatrix();
            slRotY((s16)-objects[object].angle[1]);
            slRotZ((s16)-objects[object].angle[2]);
            slCalcPoint(place[0], place[1], place[2], place);
            slPopMatrix();
            objects[object].work[8] = (place[0] >= 0 ? 16 : -12);
            objects[object].work[9] = (place[1] >= 0 ? 16 : -12);
            objects[object].work[10] = (place[2] >= 0 ? 8 : -6);
        }
        if (!(objects[object].age + object & 3)) {
            get_player_position(&objects[object].position, place);
            angles_between(&objects[object].position, place, angles);
            objects[object].work[2] = angles[0];
            objects[object].work[3] = angles[1];
        }
        objects[object].angle[1] = turn_angle(objects[object].angle[1], objects[object].work[2], 1024);
        objects[object].angle[2] = turn_angle(objects[object].angle[2], objects[object].work[3], 1024);
        if (!objects[object].work[6]) {
            place[0] = objects[object].work[8] << 16;
            place[1] = objects[object].work[9] << 16;
            place[2] = objects[object].work[10] << 16;
            for (i = 0; i <= 2; i++) {
                if (place[i] >= 0) {
                    if (objects[object].speed[i] < place[i])
                        objects[object].speed[i] += 0xC000;
                } else if (objects[object].speed[i] > place[i])
                    objects[object].speed[i] -= 0xC000;
            }
        }
        slPushUnitMatrix();
        slRotY(objects[object].angle[1]);
        slRotZ(objects[object].angle[2]);
        slCalcPoint(objects[object].speed[0], objects[object].speed[1], objects[object].speed[2], place);
        slPopMatrix();
        add_to_vector(&objects[object].position, place);
        value = abs(place[0]) + abs(place[1]);
        value = abs(place[2]) + value;
        if (value > 0x140000) {
            if (objects[object].age > 192) {
                objects[object].step++;
                objects[object].speed[0] = place[0];
                objects[object].speed[1] = place[1];
                objects[object].speed[2] = place[2];
            }
        }
        value = (strength >> 3) + 3072;
        if (!(objects[object].age & 7) && slRandom() < value)
            objects[object].work[16] = (strength >> 12) + 4;
        if (objects[object].work[16]) {
            if (!(objects[object].hit & 256) && !(objects[object].work[16] & 1)) {
                slPushUnitMatrix();
                slTranslate(objects[object].position[0], objects[object].position[1], objects[object].position[2]);
                rotate_matrix(7, &objects[object].angle);
                slCalcPoint(0x280000, -0x180000, 0x80000, place);
                new_shot(3, place, 0x8014, objects[object].angle[1], objects[object].angle[2]);
                slCalcPoint(0x280000, -0x180000, -0x80000, place);
                new_shot(3, place, 0x8014, objects[object].angle[1], objects[object].angle[2]);
                slPopMatrix();
            }
            objects[object].work[16]--;
        }
        break;
    case 1:
        add_to_vector(&objects[object].position, &objects[object].speed);
        break;
    }
    if (!objects[object].work[6]) {
        if (check_map(&objects[object].place)) {
            if (objects[object].step)
                objects[object].life -= 16;
            objects[object].life -= 16;
            if (objects[object].life < 0)
                objects[object].life = 0;
            objects[object].speed[0] = -objects[object].speed[0];
            objects[object].speed[1] = -objects[object].speed[1];
            objects[object].speed[2] = -objects[object].speed[2];
            objects[object].work[6] = 4;
        }
    } else
        objects[object].work[6]--;
    if (check_far(&objects[object].position) < 0)
        free_object_parts(object);
    if (!objects[object].life) {
        objects[object].argument = 0;
        scatter_in_space(object);
    }
}
