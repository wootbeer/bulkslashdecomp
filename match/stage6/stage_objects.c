/* Stage objects */
#include "stage.h"

extern Player player;
extern Object objects[112];
extern Shot shots[64];
extern u8 free_shot_count;
extern s32 slSquart(), new_shot(), check_far(), free_object_parts(), put_on_ground(), scatter_object(), slRandom(), get_map_height();
extern s32 slCalcPoint(), slSin(), slMulFX(), slDivFX(), angles_between(), slPopMatrix(), slPushUnitMatrix(), remove_object_parts();
extern s32 angles_to_vector();
extern void slLoadTranslate(), slRotY(), add_to_vector();

s32 flat_distance_to_player(Vector *position2)
{
    u16 values[2];

    values[0] = (u32)(player.position.x - position2->x) >> 16;
    values[1] = (u32)(player.position.z - position2->z) >> 16;
    return slSquart((s16)values[0] * (s16)values[0] + (s16)values[1] * (s16)values[1]) * 0x10000;
}

void set_parts_argument(s32 object, u16 argument)
{
    object = objects[object].root;
    do {
        objects[object].argument = argument;
        object = objects[object].after;
    } while (object >= 0);
}

void shoot_snake(Vector *position, s16 yaw, s16 pitch)
{
    s16 shot, shot2, value, i;
    s32 shot3;

    if (free_shot_count > 7) {
        shot = -1;
        shot2 = -1;
        value = 0;
        for (i = 0; i <= 7; i++) {
            shot3 = shot;
            shot = new_shot(16, position, value, yaw, pitch);
            if (shot2 < 0)
                shot2 = shot;
            if (shot3 >= 0)
                shots[(s16)shot3].work[7] = shot;
            shots[shot].work[6] = shot3;
            value++;
        }
        shots[shot2].work[5] = shot;
        shots[shot].work[7] = -1;
    }
}

void obj_car_or_crate(u8 object)
{
    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x8000;
        objects[object].hit_by |= -0x8000;
        objects[object].shape = 0;
        objects[object].radius = 24;
        objects[object].life = 32;
        objects[object].turn_order = 7;
        objects[object].model = 88;
        if (slRandom() > 0x8000)
            objects[object].frame++;
        put_on_ground(object);
        if (!objects[object].argument) {
            objects[object].model += 2;
            objects[object].position.y -= 0x80000;
            objects[object].angle.y = slRandom();
        }
    }
    if (check_far(&objects[object].position))
        free_object_parts(object);
    else if (!objects[object].life) {
        objects[object].number = 0;
        scatter_object(object);
    }
}

void giant_aim_foot(s32 foot, s16 *three_words)
{
    s16 height;
    Vector place;

    slCalcPoint(*three_words * 0x10000, three_words[1] * 0x10000, three_words[2] * 0x10000, &place);
    objects[foot].work[8] = (u32)place.x >> 16;
    objects[foot].work[10] = (u32)place.z >> 16;
    height = get_map_height(&place);
    objects[foot].work[9] = -(((u32)(height & 0x7F00) >> 4) + (height & 127) * 16 + 110);
    objects[foot].work[12] = (u32)objects[foot].position.x >> 16;
    objects[foot].work[13] = (u32)objects[foot].position.y >> 16;
    objects[foot].work[14] = (u32)objects[foot].position.z >> 16;
}

void giant_move_foot(s32 object)
{
    s32 frames, done;

    if (objects[object].work[0]) {
        objects[object].work[1]++;
        frames = objects[object].work[0] << 16;
        done = objects[object].work[1] << 16;
        done = slDivFX(frames, done);
        objects[object].position.y = (objects[object].work[9] - objects[object].work[13]) * done + (objects[object].work[13] << 16);
        objects[object].position.y += slMulFX(-objects[object].work[0] >> 1 << 16, slSin((u16)done >> 1));
        objects[object].position.x = (objects[object].work[8] - objects[object].work[12]) * done + (objects[object].work[12] << 16);
        objects[object].position.z = (objects[object].work[10] - objects[object].work[14]) * done + (objects[object].work[14] << 16);
        if (objects[object].work[0] == objects[object].work[1])
            objects[object].work[0] = 0;
    }
}

void giant_join_leg(s32 foot, s32 leg)
{
    Vector place, place2;
    Point value;

    if (leg < 0) {
        if (foot >= 0)
            objects[foot].angle.z += objects[foot].work[4];
    } else {
        slCalcPoint(objects[leg].position.x, objects[leg].position.y, objects[leg].position.z, &place);
        angles_between(&place, &objects[foot].position, &value);
        slPushUnitMatrix();
        slLoadTranslate(objects[foot].position.x, objects[foot].position.y, objects[foot].position.z);
        slRotY((s16)(-value.x));
        slCalcPoint(-0x300000, -0x580000, 0, &place2);
        slPopMatrix();
        angles_between(&place, &place2, &value);
        objects[leg].angle.y = value.x;
        objects[leg].angle.z = value.y;
        objects[foot].angle.y = value.x;
        value.x = (u32)(place2.x - place.x) >> 16;
        value.y = (u32)(place2.y - place.y) >> 16;
        value.z = (u32)(place2.z - place.z) >> 16;
        objects[leg].scale.x = slDivFX(0x400000, slSquart((s16)value.x * (s16)value.x + (s16)value.y * (s16)value.y + (s16)value.z * (s16)value.z) * 0x10000);
    }
}

void giant_place_foot(s32 foot, s32 place)
{
    giant_aim_foot(foot, place);
    objects[foot].position.x = objects[foot].work[8] * 0x10000;
    objects[foot].position.y = objects[foot].work[9] * 0x10000;
    objects[foot].position.z = objects[foot].work[10] * 0x10000;
}

s16 giant_check_part(s32 object)
{
    if (object >= 0 && !objects[object].life) {
        object = remove_object_parts(object, objects[object].index, 1);
        objects[object].argument = 0;
        scatter_object(object);
        object = -1;
    }
    return object;
}

void obj_snow_spray(u8 object)
{
    s32 sizes[3] = {0x40000, 0x20000, 0x20000};
    u16 speed;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x8000;
        objects[object].height = 200;
        speed = (objects[object].argument & 0xFF00) >> 8;
        objects[object].argument &= 3;
        objects[object].turn_order = 2;
        objects[object].model = objects[object].argument + 82;
        objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = sizes[objects[object].argument]));
        angles_to_vector(objects[object].angle.y, 0, speed * 0x10000, &objects[object].speed);
        objects[object].age = 1;
    } else {
        switch (objects[object].argument) {
        case 0:
            objects[object].scale.y -= 0x8000;
            objects[object].scale.z -= 0x8000;
            add_to_vector(&objects[object].position, &objects[object].speed);
            break;
        case 1:
            objects[object].scale.y -= 0x4000;
            objects[object].scale.x += 0x2000;
            objects[object].scale.z += 0x2000;
            break;
        case 2:
            objects[object].scale.y -= 0x4000;
            objects[object].scale.x += 0x2000;
            add_to_vector(&objects[object].position, &objects[object].speed);
            break;
        }
        if (objects[object].age == 8)
            free_object_parts(object);
    }
}
