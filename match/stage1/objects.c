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

void run_object(s32 routine, s32 number)
{
    (*((void (*)())routine))(number);
    objects[number].age++;
}

void normalize_vector(Vector *x_y_z)
{
    s32 distance2;

    distance2 = slSquart((x_y_z->x >> 16) * (x_y_z->x >> 16) + (x_y_z->y >> 16) * (x_y_z->y >> 16) + (x_y_z->z >> 16) * (x_y_z->z >> 16));
    if (distance2) {
        x_y_z->x = slDivFX(distance2 * 0x10000, x_y_z->x);
        x_y_z->y = slDivFX(distance2 * 0x10000, x_y_z->y);
        x_y_z->z = slDivFX(distance2 * 0x10000, x_y_z->z);
    }
}

s32 distance(Vector *position, Vector *position2)
{
    Point value;

    value.x = position2->x - position->x >> 16;
    value.y = position2->y - position->y >> 16;
    value.z = position2->z - position->z >> 16;
    return slSquart(value.x * value.x + value.y * value.y + value.z * value.z) * 0x10000;
}

void distance_to_player(s32 position2)
{
    distance(position2, &player.position);
}

void aim_at_player(Vector *position, s32 speed, Vector *x_y_z)
{
    direction_to_player(position, x_y_z);
    x_y_z->x = slMulFX(x_y_z->x, speed);
    x_y_z->y = slMulFX(x_y_z->y, speed);
    x_y_z->z = slMulFX(x_y_z->z, speed);
}

s32 check_far(Vector *position2)
{
    s32 dx, dz, result;

    if (!camera) {
        dx = position2->x - player.position.x;
        if (dx < 0)
            dx = -dx;
        if (dx <= 0x6000000) {
            dz = position2->z - player.position.z;
            if (dz < 0)
                dz = -dz;
            result = -1;
            if (dz <= 0x6000000) {
                if (position2->y >= highest_y * 0x10000 && position2->y <= data_0605DEF0 * 0x10000) {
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

s32 check_far_shot(Vector *position2)
{
    s32 dx, dz, result;

    if (!camera) {
        dx = position2->x - player.position.x;
        if (dx < 0)
            dx = -dx;
        if (dx <= 0x4000000) {
            dz = position2->z - player.position.z;
            if (dz < 0)
                dz = -dz;
            result = -1;
            if (dz <= 0x4000000) {
                if (position2->y >= highest_y * 0x10000 && position2->y <= data_0605DEF0 * 0x10000) {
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

s32 free_object(s8 number2)
{
    objects[number2].flags = 0;
    if (objects[number2].number)
        object_placed[objects[number2].number & 4095] = 0;
}

void free_object_parts(s8 number)
{
    while (number >= 0) {
        free_object(number);
        number = objects[number].after;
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

void remove_object_part(s8 number, u8 which_part)
{
    remove_object_parts(number, which_part, 1);
}

void remove_this_part(s8 number)
{
    remove_parts_from(number, 1);
}

void add_object_part(s8 number)
{
    add_object_parts(number, 1);
}

void free_objects_from_kind(u8 kind2)
{
    s32 i;

    for (i = 0; i <= 111; i++) {
        if (objects[i].flags & 1 && objects[i].kind >= (u16)kind2)
            free_object((s8)i);
    }
}

void free_all_enemies(void)
{
    free_objects_from_kind(16);
}

void kill_objects_from_kind(u8 kind2)
{
    s32 i;

    for (i = 0; i <= 111; i++) {
        if (objects[i].flags & 1 && objects[i].kind >= kind2)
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

void set_object_parents(s8 number, s8 *parent2)
{
    s32 value;

    value = 0;
    while (number >= 0) {
        objects[number].parent = parent2[value++];
        number = objects[number].after;
    }
}

void put_on_ground(s8 number)
{
    s32 height;

    height = get_map_height(&objects[number].position);
    if (height)
        objects[number].position.y = (((height & 0x7F00) >> 8) + (height & 127)) * -0x100000;
}

void angles_to_player_xy(Vector *position2, s16 *two_angles)
{
    s32 dz;

    *two_angles = slAtan(player.position.x - position2->x, player.position.y - position2->y);
    dz = player.position.z - position2->z;
    two_angles[1] = -slAtan(slSquart((player.position.x - position2->x >> 16) * (player.position.x - position2->x >> 16) + (player.position.y - position2->y >> 16) * (player.position.y - position2->y >> 16)) * 0x10000, dz);
}

void angles_to_player(Vector *position2, s16 *two_angles)
{
    s32 dy;

    *two_angles = slAtan(player.position.x - position2->x, player.position.z - position2->z);
    dy = player.position.y - position2->y;
    two_angles[1] = -slAtan(slSquart((player.position.x - position2->x >> 16) * (player.position.x - position2->x >> 16) + (player.position.z - position2->z >> 16) * (player.position.z - position2->z >> 16)) * 0x10000, dy);
}

void angles_to_player_yz(Vector *place, s16 *to)
{
    s32 dx;

    *to = slAtan(player.position.y - place->y, player.position.z - place->z);
    dx = player.position.x - place->x;
    to[1] = -slAtan(slSquart((player.position.y - place->y >> 16) * (player.position.y - place->y >> 16) + (player.position.z - place->z >> 16) * (player.position.z - place->z >> 16)) * 0x10000, dx);
}

void angles_between(Vector *from, Vector *to, s16 *two_angles)
{
    s32 dy;

    *two_angles = slAtan(to->x - from->x, to->z - from->z);
    dy = to->y - from->y;
    two_angles[1] = -slAtan(slSquart((to->x - from->x >> 16) * (to->x - from->x >> 16) + (to->z - from->z >> 16) * (to->z - from->z >> 16)) * 0x10000, dy);
}

void angles_to_direction(s16 yaw, s16 pitch, Vector *x_y_z)
{
    s32 cosine, cosine2;

    cosine = slCos(pitch);
    x_y_z->x = slMulFX(slCos(yaw), cosine);
    x_y_z->y = -slSin(pitch);
    cosine2 = slCos(pitch);
    x_y_z->z = slMulFX(slSin(yaw), cosine2);
}

void angles_to_vector(s16 yaw, s16 pitch, Vector *length, Vector *x_y_z)
{
    angles_to_direction(yaw, pitch, x_y_z);
    x_y_z->x = slMulFX(x_y_z->x, length);
    x_y_z->y = slMulFX(x_y_z->y, length);
    x_y_z->z = slMulFX(x_y_z->z, length);
}

s32 side_of_x(x)
    s16 x;
{
    if (x < 0)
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

void side_of_direction(s16 x, s16 z)
{
    s32 value, value2;

    value = x;
    if (x < 0)
        value = -x;
    value2 = z;
    if (z < 0)
        value2 = -z;
    if (value >= value2)
        side_of_x(x, z);
    else
        side_of_z(x, z);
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

s32 limit_by_square(s16 side, s16 x, s16 z, s32 radius_squared, s32 limits)
{
    s16 values[2];
    s32 value;

    nearest_point_of_square(side, x, z, values);
    value = values[0] * values[0];
    value += values[1] * values[1];
    if ((u32)value < radius_squared) {
        push_limit_to_circle(side, values[0], values[1], (s16)radius_squared, limits);
        return 0;
    }
    return 1;
}

void new_object(u8 kind, Vector *position, u16 argument, u8 the_end)
{
    if (kind <= 13)
        new_effect(kind, position, argument, the_end);
    else
        new_enemy(kind, position, argument, the_end);
}
