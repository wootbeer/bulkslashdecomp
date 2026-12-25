/* Objects */
#include "stage.h"

typedef struct { u8 f0; u8 f1; } Of_data_0605A42C;
extern Object objects[112];
extern s16 data_0605C9D8, data_0605F794, data_0605F79A, data_060682E0, no_new_objects, stage, targets_left, data_0605DEF0, highest_y;
extern s16 data_060681C2, data_06069410;
extern s8 data_06067D80[], free_effects[], free_flybys[], free_objects[], object_destroyed[];
extern u8 free_effect_count, free_flyby_count, free_object_count, object_placed[];
extern Player player;
extern u16 camera;
extern Shot shots[64];
extern Of_data_0605A42C data_0605A42C[];
extern s32 slDivFX(), slSquart(), slMulFX(), remove_object_parts(), add_object_parts(), slRandom(), get_map_height(), slAtan(), slSquartFX();
extern s32 slCos(), slSin(), new_effect(), new_enemy(), init_object(), new_flyby(), slCalcPoint(), slPopMatrix(), slPushUnitMatrix();
extern void direction_to_player(), remove_parts_from(), slRotY(), slTranslate();

void init_objects(void)
{
    s16 value[8] = {5, 5, 0, 4, 5, 4, 8};
    s32 i;

    for (i = 0; i <= 111; i++) {
        objects[i].flags = 0;
        objects[i].hit = 0;
        objects[i].matrix_flags = 0;
        objects[i].hit_by = 0;
        objects[i].kind = 0;
        objects[i].number = 0;
        objects[i].shape = 0;
        objects[i].radius = 0;
        objects[i].height = 0;
        objects[i].position.z = 0;
        objects[i].position.y = 0;
        objects[i].position.x = 0;
        objects[i].speed.z = 0;
        objects[i].speed.y = 0;
        objects[i].speed.x = 0;
        objects[i].middle.x = (objects[i].middle.y = (objects[i].middle.z = 0));
        objects[i].offset.z = 0;
        objects[i].offset.y = 0;
        objects[i].offset.x = 0;
        objects[i].angle.x = (objects[i].angle.y = (objects[i].angle.z = 0));
        objects[i].scale.x = (objects[i].scale.y = (objects[i].scale.z = 0));
        objects[i].turn_order = 0;
        objects[i].parts = (objects[i].root = (objects[i].before = (objects[i].after = 0)));
        objects[i].index = 0;
        objects[i].parent = 0;
        objects[i].model = 0;
        objects[i].frame = 0;
        objects[i].sprite_flags = 0;
        objects[i].color = 0;
        objects[i].sprite_scale = 0;
        objects[i].sprite_angle = 0;
        objects[i].step = 0;
        objects[i].life = 0;
        objects[i].points = 0;
        objects[i].argument = 0;
        objects[i].age = 0;
        objects[i].unknown_7A = 0;
        objects[i].hidden = 0;
        objects[i].damage = 0;
        objects[i].damage_type = 3;
        objects[i].work[0] = (objects[i].work[1] = (objects[i].work[2] = (objects[i].work[3] = 0)));
        objects[i].work[4] = (objects[i].work[5] = (objects[i].work[6] = (objects[i].work[7] = 0)));
        objects[i].work[8] = (objects[i].work[9] = (objects[i].work[10] = (objects[i].work[11] = 0)));
        objects[i].work[12] = (objects[i].work[13] = (objects[i].work[14] = (objects[i].work[15] = 0)));
        objects[i].work[16] = (objects[i].work[17] = (objects[i].work[18] = (objects[i].work[19] = 0)));
        objects[i].work[20] = (objects[i].work[21] = (objects[i].work[22] = (objects[i].work[23] = 0)));
        objects[i].work[24] = (objects[i].work[25] = (objects[i].work[26] = (objects[i].work[27] = 0)));
        objects[i].work[28] = (objects[i].work[29] = (objects[i].work[30] = (objects[i].work[31] = 0)));
    }
    free_object_count = 64;
    for (i = 0; i <= 63; i++)
        free_objects[i] = i;
    free_flyby_count = 16;
    for (i = 0; i <= 15; i++)
        free_flybys[i] = i + 64;
    free_effect_count = 32;
    for (i = 0; i <= 31; i++)
        free_effects[i] = i + 80;
    for (i = 0; i <= 1023; i++)
        data_06067D80[i] = 0;
    no_new_objects = 0;
    targets_left = value[stage];
    data_0605C9D8 = 0;
    data_0605F794 = (data_0605F79A = (data_060682E0 = 0));
    for (i = 0; i <= 255; i++)
        object_destroyed[i] = 0;
}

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

void explode_object(s8 number)
{
    s8 next;

    do {
        objects[number].flags &= 0x7CFB;
        objects[number].flags |= 2;
        objects[number].matrix_flags &= -2;
        objects[number].hit_by &= 0x7F7F;
        objects[number].kind = 15;
        objects[number].position.x = objects[number].matrix.place.x;
        objects[number].position.y = objects[number].matrix.place.y;
        objects[number].position.z = objects[number].matrix.place.z;
        objects[number].parts = 1;
        objects[number].root = number;
        objects[number].before = -1;
        next = objects[number].after;
        objects[number].after = -1;
        objects[number].index = 0;
        objects[number].parent = 0;
        number = next;
    } while (number >= 0);
}

void scatter_object(s8 number)
{
    s8 next;
    s32 slRandom2;

    do {
        objects[number].flags &= -773;
        objects[number].flags |= -0x7FFE;
        objects[number].matrix_flags &= 0x7F7E;
        objects[number].hit_by &= 0x7F7F;
        objects[number].kind = 14;
        objects[number].position.x = objects[number].matrix.place.x;
        objects[number].position.y = objects[number].matrix.place.y;
        objects[number].position.z = objects[number].matrix.place.z;
        objects[number].angle.x = 0;
        objects[number].angle.y = 0;
        objects[number].angle.z = 0;
        objects[number].parts = 1;
        objects[number].root = number;
        objects[number].before = -1;
        next = objects[number].after;
        objects[number].after = -1;
        objects[number].index = 0;
        objects[number].parent = -1;
        objects[number].speed.x = slMulFX(slRandom(), 0x40000) - 0x20000;
        objects[number].speed.y = -slMulFX(slRandom(), 0x80000) - 0x40000;
        objects[number].speed.z = slMulFX(slRandom(), 0x40000) - 0x20000;
        slRandom2 = slRandom();
        slRandom2 &= 7;
        if (!(slRandom2 & 1))
            objects[number].angle.x = 2048;
        else
            objects[number].angle.x = -2048;
        if (!(slRandom2 & 2))
            objects[number].angle.y = 2048;
        else
            objects[number].angle.y = -2048;
        if (!(slRandom2 & 4))
            objects[number].angle.z = 2048;
        else
            objects[number].angle.z = -2048;
        number = next;
    } while (number >= 0);
}

void put_on_ground(s8 number)
{
    s32 height;

    height = get_map_height(&objects[number].position);
    if (height)
        objects[number].position.y = (((height & 0x7F00) >> 8) + (height & 127)) * -0x100000;
}

void print_hex_2(u16 number, s16 *where)
{
    u8 at = 0;
    u8 c;

    c = ((number >> 4) | 48) & 63;
    if (c > '9')
        c += 7;
    where[at++] = c * 2;
    c = (number | 48) & 63;
    if (c > '9')
        c += 7;
    where[at] = c * 2;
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

void angles_of_vector(Vector *x_y_z, s16 *two_angles)
{
    two_angles[0] = slAtan(x_y_z->x, x_y_z->z);
    two_angles[1] = -slAtan(slSquartFX(slMulFX(x_y_z->x, x_y_z->x) + slMulFX(x_y_z->z, x_y_z->z)), x_y_z->y);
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

void push_limit_to_circle(s16 side, s16 x, s16 z, s16 radius_squared, s32 *limits)
{
    s32 distance2;

    switch (side) {
    case 0:
        distance2 = z * 0x10000 + slSquartFX((radius_squared - x * x) * 0x10000);
        if (distance2 > *limits)
            *limits = distance2;
        break;
    case 1:
        distance2 = x * 0x10000 + slSquartFX((radius_squared - z * z) * 0x10000);
        if (distance2 > limits[1])
            limits[1] = distance2;
        break;
    case 2:
        distance2 = z * 0x10000 - slSquartFX((radius_squared - x * x) * 0x10000);
        if (distance2 < limits[2])
            limits[2] = distance2;
        break;
    case 3:
        distance2 = x * 0x10000 - slSquartFX((radius_squared - z * z) * 0x10000);
        if (distance2 < limits[3])
            limits[3] = distance2;
        break;
    }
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

s32 new_object_parts(u8 kind, s32 position, u16 argument, u8 the_end, u8 how_many)
{
    s8 i, r, from;

    if (!how_many || how_many > free_object_count)
        return -1;
    if (the_end)
        from = free_object_count - how_many;
    else
        from = 0;
    r = init_object(kind, position, (s16)argument, &free_objects[from], (s8)how_many);
    free_object_count -= how_many;
    if (!the_end && free_object_count) {
        from = how_many;
        for (i = 0; i < free_object_count; i++)
            free_objects[i] = free_objects[from++];
    }
    return r;
}

void flyby_task(void)
{
    s32 product;
    s16 object;
    Vector place;

    switch (data_0605F794) {
    case 0:
        if (data_0605F79A) {
            if (!(--data_0605F79A)) {
                object = slRandom() & 7;
                if (data_0605A42C[object].f1) {
                    data_0605F794++;
                    data_06069410 = object;
                    data_060682E0 = data_0605A42C[data_06069410].f1;
                    data_060681C2 = player.yaw - 0x4000;
                }
            }
        } else
            data_0605F79A = (slRandom() & 127) + 256;
        break;
    case 1:
        if (!(data_0605F79A & 3)) {
            slPushUnitMatrix();
            slTranslate(player.position.x, player.position.y, player.position.z);
            slRotY(data_060681C2);
            product = slMulFX(0x4000000, slRandom()) - 0x2000000;
            slCalcPoint(0x6000000, slMulFX(0x1000000, slRandom()) - 0x800000, product, &place);
            slPopMatrix();
            if (place.y > -0xC80000)
                place.y = -0x2000000;
            object = new_flyby(data_0605A42C[data_06069410].f0, &place, 0, 1);
            if (object >= 0)
                objects[object].angle.y = -0x8000 - data_060681C2;
            if (!(--data_060682E0)) {
                data_0605F794 = 0;
                data_0605F79A = -1;
            }
        }
        data_0605F79A++;
        break;
    }
}
