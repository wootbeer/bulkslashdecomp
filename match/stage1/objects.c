/* Objects */
#include "stage.h"

extern Object objects[112];
extern Player player;
extern u16 camera;
extern s16 data_0605DEF0, highest_y;
extern u8 object_placed[];
extern Shot shots[64];
extern s32 slDivFX(), slSquart(), slMulFX(), remove_object_parts(), add_object_parts(), get_map_height(), slAtan(), slCos(), slSin();
extern s32 new_effect(), new_enemy();
extern void direction_to_player(), remove_parts_from(), push_limit_to_circle();

void run_object(s32 which, s32 object)
{
    (*((void (*)())which))(object);
    objects[object].age++;
}

void normalize_vector(Vector *place)
{
    s32 distance2;

    distance2 = slSquart((place->x >> 16) * (place->x >> 16) + (place->y >> 16) * (place->y >> 16) + (place->z >> 16) * (place->z >> 16));
    if (distance2) {
        place->x = slDivFX(distance2 * 0x10000, place->x);
        place->y = slDivFX(distance2 * 0x10000, place->y);
        place->z = slDivFX(distance2 * 0x10000, place->z);
    }
}

s32 distance(Vector *place, Vector *place2)
{
    Point value;

    value.x = place2->x - place->x >> 16;
    value.y = place2->y - place->y >> 16;
    value.z = place2->z - place->z >> 16;
    return slSquart(value.x * value.x + value.y * value.y + value.z * value.z) * 0x10000;
}

void distance_to_player(s32 which)
{
    distance(which, &player.position);
}

void aim_at_player(Vector *place, s32 value, Vector *place2)
{
    direction_to_player(place, place2);
    place2->x = slMulFX(place2->x, value);
    place2->y = slMulFX(place2->y, value);
    place2->z = slMulFX(place2->z, value);
}

s32 check_far(Vector *place)
{
    s32 dx, dz, result;

    if (!camera) {
        dx = place->x - player.position.x;
        if (dx < 0)
            dx = -dx;
        if (dx <= 0x6000000) {
            dz = place->z - player.position.z;
            if (dz < 0)
                dz = -dz;
            result = -1;
            if (dz <= 0x6000000) {
                if (place->y >= highest_y * 0x10000 && place->y <= data_0605DEF0 * 0x10000) {
                    result = 0;
                    return result;
                }
                return -1;
            }
            return result;
        }
        result = -1;
        return result;
    }
    result = 0;
    return result;
}

s32 check_far_shot(Vector *place)
{
    s32 dx, dz, result;

    if (!camera) {
        dx = place->x - player.position.x;
        if (dx < 0)
            dx = -dx;
        if (dx <= 0x4000000) {
            dz = place->z - player.position.z;
            if (dz < 0)
                dz = -dz;
            result = -1;
            if (dz <= 0x4000000) {
                if (place->y >= highest_y * 0x10000 && place->y <= data_0605DEF0 * 0x10000) {
                    result = 0;
                    return result;
                }
                return -1;
            }
            return result;
        }
        result = -1;
        return result;
    }
    result = 0;
    return result;
}

s32 free_object(s8 object)
{
    objects[object].flags = 0;
    if (objects[object].number)
        object_placed[objects[object].number & 4095] = 0;
}

void free_object_parts(s8 object)
{
    while (object >= 0) {
        free_object(object);
        object = objects[object].after;
    }
}

void free_later_parts(s8 object2, u8 parts2, s32 amount, s32 object3)
{
    s8 i, object;

    object = objects[object2].root;
    for (i = 0; i < parts2; i++) {
        objects[object].parts = parts2;
        object3 = object;
        object = objects[object].after;
    }
    objects[object3].after = -1;
    free_object_parts(object);
}

void remove_object_part(s8 which, u8 value)
{
    remove_object_parts(which, value, 1);
}

void remove_this_part(s8 which)
{
    remove_parts_from(which, 1);
}

void add_object_part(s8 which)
{
    add_object_parts(which, 1);
}

void free_objects_from_kind(u8 which)
{
    s32 i;

    for (i = 0; i <= 111; i++) {
        if (objects[i].flags & 1 && objects[i].kind >= (u16)which)
            free_object((s8)i);
    }
}

void free_all_enemies(void)
{
    free_objects_from_kind(16);
}

void kill_objects_from_kind(u8 which)
{
    s32 i;

    for (i = 0; i <= 111; i++) {
        if (objects[i].flags & 1 && objects[i].kind >= which)
            objects[i].life = 0;
    }
}

void kill_all_objects(void)
{
    kill_objects_from_kind(0);
}

void clear_shots(void)
{
    s32 i;

    for (i = 0; i <= 63; i++)
        shots[i].flags = 0;
}

void set_object_parents(s8 object, s8 *to)
{
    s32 value;

    value = 0;
    while (object >= 0) {
        objects[object].parent = to[value++];
        object = objects[object].after;
    }
}

void put_on_ground(s8 object)
{
    s32 height;

    height = get_map_height(&objects[object].position);
    if (height)
        objects[object].position.y = (((height & 0x7F00) >> 8) + (height & 127)) * -0x100000;
}

void angles_to_player_xy(Vector *place, s16 *to)
{
    s32 dz;

    *to = slAtan(player.position.x - place->x, player.position.y - place->y);
    dz = player.position.z - place->z;
    to[1] = -slAtan(slSquart((player.position.x - place->x >> 16) * (player.position.x - place->x >> 16) + (player.position.y - place->y >> 16) * (player.position.y - place->y >> 16)) * 0x10000, dz);
}

void angles_to_player(Vector *place, s16 *to)
{
    s32 dy;

    *to = slAtan(player.position.x - place->x, player.position.z - place->z);
    dy = player.position.y - place->y;
    to[1] = -slAtan(slSquart((player.position.x - place->x >> 16) * (player.position.x - place->x >> 16) + (player.position.z - place->z >> 16) * (player.position.z - place->z >> 16)) * 0x10000, dy);
}

void angles_to_player_yz(Vector *place, s16 *to)
{
    s32 dx;

    *to = slAtan(player.position.y - place->y, player.position.z - place->z);
    dx = player.position.x - place->x;
    to[1] = -slAtan(slSquart((player.position.y - place->y >> 16) * (player.position.y - place->y >> 16) + (player.position.z - place->z >> 16) * (player.position.z - place->z >> 16)) * 0x10000, dx);
}

void angles_between(Vector *place, Vector *place2, s16 *to)
{
    s32 dy;

    *to = slAtan(place2->x - place->x, place2->z - place->z);
    dy = place2->y - place->y;
    to[1] = -slAtan(slSquart((place2->x - place->x >> 16) * (place2->x - place->x >> 16) + (place2->z - place->z >> 16) * (place2->z - place->z >> 16)) * 0x10000, dy);
}

void angles_to_direction(s16 which, s16 value, Vector *place)
{
    s32 cosine, cosine2;

    cosine = slCos(value);
    place->x = slMulFX(slCos(which), cosine);
    place->y = -slSin(value);
    cosine2 = slCos(value);
    place->z = slMulFX(slSin(which), cosine2);
}

void angles_to_vector(s16 which, s16 value, Vector *place, Vector *place2)
{
    angles_to_direction(which, value, place2);
    place2->x = slMulFX(place2->x, place);
    place2->y = slMulFX(place2->y, place);
    place2->z = slMulFX(place2->z, place);
}

s32 side_of_x(which)
    s16 which;
{
    if (which < 0)
        return 1;
    return 3;
}

s32 side_of_z(which, value)
    s32 which;
    s16 value;
{
    if (value < 0)
        return 0;
    return 2;
}

void side_of_direction(s16 which, s16 value3)
{
    s32 value, value2;

    value = which;
    if (which < 0)
        value = -which;
    value2 = value3;
    if (value3 < 0)
        value2 = -value3;
    if (value >= value2)
        side_of_x(which, value3);
    else
        side_of_z(which, value3);
}

s32 nearest_point_of_square(s16 which, s16 value, s16 amount, s16 *to)
{
    switch (which) {
    case 0:
        if (value < 0)
            if (value < -8)
                *to = value + 8;
            else
                *to = 0;
        else if (value > 8)
            *to = value - 8;
        else
            *to = 0;
        to[1] = amount + 8;
        break;
    case 1:
        *to = value + 8;
        if (amount < 0)
            if (amount < -8)
                to[1] = amount + 8;
            else
                to[1] = 0;
        else if (amount > 8)
            to[1] = amount - 8;
        else
            to[1] = 0;
        break;
    case 2:
        if (value < 0)
            if (value < -8)
                *to = value + 8;
            else
                *to = 0;
        else if (value > 8)
            *to = value - 8;
        else
            *to = 0;
        to[1] = amount - 8;
        break;
    case 3:
        *to = value - 8;
        if (amount < 0)
            if (amount < -8)
                to[1] = amount + 8;
            else
                to[1] = 0;
        else if (amount > 8)
            to[1] = amount - 8;
        else
            to[1] = 0;
        break;
    }
}

s32 limit_by_square(s16 which, s16 value2, s16 amount, s32 mode, s32 extra)
{
    s16 values[2];
    s32 value;

    nearest_point_of_square(which, value2, amount, values);
    value = values[0] * values[0];
    value += values[1] * values[1];
    if ((u32)value < mode) {
        push_limit_to_circle(which, values[0], values[1], (s16)mode, extra);
        return 0;
    }
    return 1;
}

void new_object(u8 which, Vector *place, u16 amount, u8 mode)
{
    if (which <= 13)
        new_effect(which, place, amount, mode);
    else
        new_enemy(which, place, amount, mode);
}
