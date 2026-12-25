/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct { s16 flags, hit, matrix_flags, hit_by; u16 kind; s16 number; u8 damage_type, shape; u16 radius, height; s16 step; FIXED position[3], speed[3], offset[3], hit_from[3], scale[3]; s16 middle[3]; u16 turn_order; s16 angle[3]; u8 parts, root; s8 before, after; u8 index, parent; s16 hidden; u16 model, frame; s16 sprite_flags; u16 color; ANGLE sprite_angle; FIXED sprite_scale; s16 life; u16 points, age, unknown_7A; s16 argument; u16 damage; FIXED m[3][3], place[3]; s16 work[32]; } ObjectArrays;
extern s32 check_far(), check_map(), distance_to_player(), free_object_parts(), new_shot(), slRandom(), slSin();
extern ObjectArrays objects[];
extern Player player;
void obj_homing_mine(s8 object)
{
    s16 i;
    s16 *speeds;
    FIXED place[3];

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8160;
        objects[object].hit_by |= 0x8080;
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].turn_order = 6;
        objects[object].model = 68;
        objects[object].points = 50;
        objects[object].life = 32;
        objects[object].damage = 0;
        objects[object].angle[1] = slRandom();
        objects[object].work[1] = slRandom();
        objects[object].work[2] = slRandom();
        objects[object].work[4] = (u32)((slRandom() - 0x8000) * 32 + objects[object].position[0]) >> 16;
        objects[object].work[5] = (u32)((slRandom() - 0x8000) * 32 + objects[object].position[1]) >> 16;
        objects[object].work[6] = (u32)((slRandom() - 0x8000) * 32 + objects[object].position[2]) >> 16;
    }
    objects[object].angle[1] += 128;
    objects[object].angle[0] = slSin(objects[object].work[1]) >> 3;
    objects[object].work[1] += 512;
    place[0] = objects[object].work[4] << 16;
    place[1] = objects[object].work[5] << 16;
    place[2] = objects[object].work[6] << 16;
    if (distance_to_player(place) <= 0x1FFFFFF) {
        place[0] = player.position.x;
        place[1] = player.position.y;
        place[2] = player.position.z;
    }
    speeds = (s16 *)&objects[object] + 96;
    for (i = 0; i <= 2; i++) {
        if (place[i] >= objects[object].position[i]) {
            if (speeds[i] <= 3071)
                speeds[i] += 128;
        } else if (speeds[i] > -3072)
            speeds[i] -= 128;
        objects[object].position[i] += speeds[i] << 8;
    }
    if (objects[object].hit & 128 || objects[object].life <= 0 || check_map(&objects[object].position)) {
        objects[object].step = 1;
        objects[object].age = 0;
        new_shot(4, &objects[object].position, 0, 0, 0);
        objects[object].number = 0;
        free_object_parts(object);
    }
    if (check_far(&objects[object].position))
        free_object_parts(object);
}



