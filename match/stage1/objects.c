/* Objects */
#include "stage.h"

typedef struct { u8 kind, count; } FlybyKind;
extern Object objects[112];
extern s16 targets_left_before, flyby_state, flyby_wait, flybys_left, no_new_objects, stage, targets_left, highest_y, lowest_y, flyby_angle;
extern s16 flyby_kind;
extern s8 object_seen_before[], free_effects[], free_flybys[], free_objects[], object_destroyed[];
extern u8 free_effect_count, free_flyby_count, free_object_count, object_placed[], object_parts[];
extern u16 paused, camera;
extern s32 object_routines[];
extern Player player;
extern Shot shots[64];
extern FlybyKind flyby_kinds[];
extern s32 rotate_matrix(), slGetMatrix(), slPopMatrix(), slPushMatrix(), slDivFX(), slSquart(), slMulFX(), new_object_parts(), slRandom();
extern s32 get_map_height(), slAtan(), slSquartFX(), slCos(), slSin(), slCalcPoint(), slPushUnitMatrix();
extern void slGetTranslate(), slLoadMatrix(), slLoadTranslate(), slMultiMatrix(), slTranslate(), slUnitAngle(), slUnitMatrix(), slRotY();
extern void place_objects();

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
        object_seen_before[i] = 0;
    no_new_objects = 0;
    targets_left = value[stage];
    targets_left_before = 0;
    flyby_state = (flyby_wait = (flybys_left = 0));
    for (i = 0; i <= 255; i++)
        object_destroyed[i] = 0;
}

void run_object(s32 routine, s32 number)
{
    (*((void (*)())routine))(number);
    objects[number].age++;
}

void make_object_matrices(void)
{
    Matrix matrices[112];
    Vector place;
    s8 i, n;

    slPushMatrix();
    for (i = 0; i < 112; i++) {
        if (!(objects[i].flags & 1 && objects[i].flags & 2 && objects[i].flags < 0 && (!paused || objects[i].flags & 0x4000)))
            continue;
        slUnitMatrix(0);
        n = i;
        do {
            if (objects[n].index)
                slLoadMatrix(&matrices[objects[n].parent]);
            else if (objects[n].matrix_flags & 1)
                slLoadMatrix(&objects[objects[n].parent].matrix);
            if (objects[n].matrix_flags < 0)
                slLoadTranslate((objects[n].middle.x << 16) + objects[n].position.x, (objects[n].middle.y << 16) + objects[n].position.y, (objects[n].middle.z << 16) + objects[n].position.z);
            else
                slTranslate((objects[n].middle.x << 16) + objects[n].position.x, (objects[n].middle.y << 16) + objects[n].position.y, (objects[n].middle.z << 16) + objects[n].position.z);
            if ((s8)objects[n].matrix_flags < 0)
                slUnitAngle(0);
            rotate_matrix(objects[n].turn_order, &objects[n].angle);
            slTranslate(-(objects[n].middle.x << 16), -(objects[n].middle.y << 16), -(objects[n].middle.z << 16));
            if (objects[n].parent == 255) {
                slGetTranslate(&place);
                slMultiMatrix(&objects[n].matrix);
                slLoadTranslate(place.x, place.y, place.z);
            }
            slGetMatrix(&objects[n].matrix);
            slGetMatrix(&matrices[objects[n].index]);
            n = objects[n].after;
        } while (n >= 0);
    }
    slPopMatrix();
}

void object_task(void)
{
    s32 n, i, target, fragile;

    n = 0;
    for (i = 0; i < 64; i++) {
        if (!(objects[i].flags & 1))
            free_objects[n++] = i;
    }
    free_object_count = n;
    n = 0;
    for (i = 64; i < 80; i++) {
        if (!(objects[i].flags & 1))
            free_flybys[n++] = i;
    }
    free_flyby_count = n;
    n = 0;
    for (i = 80; i < 112; i++) {
        if (!(objects[i].flags & 1))
            free_effects[n++] = i;
    }
    free_effect_count = n;
    for (n = 0; n < 112; n++) {
        if (objects[n].flags & 1 && objects[n].flags & 2 && (!paused || objects[n].flags & 0x4000))
            run_object(object_routines[objects[n].kind], n);
        if (objects[n].flags & 1 && (!paused || (objects[n].flags & 2 && objects[n].flags & 0x4000))) {
            objects[n].hit &= 0x3F7F;
            objects[n].hit_from.x = (objects[n].hit_from.y = (objects[n].hit_from.z = 0));
        }
    }
    n = 111;
    make_object_matrices();
    fragile = (i = (target = -1));
    for (; n >= 0; n--) {
        if (objects[n].flags & 1 && objects[objects[n].root].flags < 0) {
            if ((s8)objects[n].hit_by < 0) {
                next_solid_object[n] = i;
                i = n;
            }
            if (objects[n].hit_by < 0) {
                next_target_object[n] = target;
                target = n;
            }
            if (objects[n].hit_by & 0x4000) {
                next_fragile_object[n] = fragile;
                fragile = n;
            }
        }
    }
    next_solid_object[112] = i;
    next_target_object[112] = target;
    next_fragile_object[112] = fragile;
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

void direction_to_player(Vector *position2, Vector *x_y_z)
{
    float v[3];
    u32 far;

    v[0] = player.position.x - position2->x >> 16;
    v[1] = player.position.y - position2->y >> 16;
    v[2] = player.position.z - position2->z >> 16;
    far = slSquart((u32)(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]));
    x_y_z->x = v[0] / far * 65536.0f;
    x_y_z->y = v[1] / far * 65536.0f;
    x_y_z->z = v[2] / far * 65536.0f;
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
                if (position2->y >= highest_y * 0x10000 && position2->y <= lowest_y * 0x10000) {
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
                if (position2->y >= highest_y * 0x10000 && position2->y <= lowest_y * 0x10000) {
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

s32 remove_object_parts(s8 number, u8 which, s8 count)
{
    s8 index, i, before, next, first, left;

    number = objects[number].root;
    if (which)
        for (i = 0; i < which; i++) {
            objects[number].parts -= count;
            number = objects[number].after;
        }
    first = number;
    before = objects[number].before;
    index = objects[number].index;
    for (left = count; left > 1; left--)
        number = objects[number].after;
    next = objects[number].after;
    objects[number].after = -1;
    if (before >= 0)
        objects[before].after = next;
    number = next;
    if (number >= 0) {
        objects[number].before = before;
        do {
            objects[number].parts -= count;
            objects[number].index -= count;
            if (objects[number].parent >= index)
                objects[number].parent -= count;
            number = objects[number].after;
        } while (number >= 0);
    }
    return first;
}

void remove_object_part(s8 number, u8 which_part)
{
    remove_object_parts(number, which_part, 1);
}

void remove_parts_from(s8 number, u8 count)
{
    s8 index, i, before, next, left;

    index = objects[number].index;
    for (i = objects[number].root; i != number; i = objects[i].after)
        objects[i].parts -= count;
    before = objects[number].before;
    for (left = count; left > 1; left--)
        number = objects[number].after;
    next = objects[number].after;
    objects[number].after = -1;
    if (before >= 0)
        objects[before].after = next;
    number = next;
    if (number >= 0) {
        objects[number].before = before;
        do {
            objects[number].parts -= count;
            objects[number].index -= count;
            if (objects[number].parent >= index)
                objects[number].parent -= count;
            number = objects[number].after;
        } while (number >= 0);
    }
}

void remove_this_part(s8 number)
{
    remove_parts_from(number, 1);
}

s32 add_object_parts(s8 number, u8 how_many)
{
    s8 first, last, i, index;

    first = new_object_parts(objects[number].kind, &objects[number].position, objects[number].argument, -1, how_many);
    if (first < 0)
        return -1;
    last = objects[number].root;
    while (i >= 0) {
        last = i;
        objects[i].parts += how_many;
        i = objects[i].after;
    }
    objects[last].after = first;
    objects[first].before = last;
    objects[first].flags &= ~2;
    objects[first].flags |= 4;
    index = objects[last].index + 1;
    for (i = first; i >= 0; i = objects[i].after) {
        objects[i].root = objects[last].root;
        objects[i].index = index++;
        objects[i].parts = objects[last].parts;
    }
    return first;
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

void get_angles_to_player(Vector *place, ANGLE *to)
{
    angles_to_player(place, to);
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

s32 side_of_direction(x, z)
    s16 x;
    s16 z;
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

s32 nearest_point_of_square(which, value, amount, to)
    s16 which;
    s16 value;
    s16 amount;
    s16 *to;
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

s32 limit_by_square(side, x, z, radius_squared, limits)
    s16 side;
    s16 x;
    s16 z;
    s32 radius_squared;
    s32 limits;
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

s32 init_object(u16 kind, Vector *at, s16 argument, s8 *list, s8 count)
{
    s32 flags;
    s8 first, before, n, i;

    flags = (count > 1) ? (7) : (3);
    first = *list;
    before = -1;
    i = 0;
    while (i < count) {
        n = *(list++);
        objects[n].flags = flags;
        objects[n].hit = 0;
        objects[n].matrix_flags = 0;
        objects[n].hit_by = 0;
        objects[n].kind = kind;
        objects[n].number = 0;
        objects[n].shape = 0;
        objects[n].radius = 0;
        objects[n].height = 0;
        objects[n].position.x = at->x;
        objects[n].position.y = at->y;
        objects[n].position.z = at->z;
        objects[n].speed.x = (objects[n].speed.y = (objects[n].speed.z = 0));
        objects[n].middle.x = (objects[n].middle.y = (objects[n].middle.z = 0));
        objects[n].offset.x = (objects[n].offset.y = (objects[n].offset.z = 0));
        objects[n].scale.x = (objects[n].scale.y = (objects[n].scale.z = 0x10000));
        objects[n].angle.x = 0;
        objects[n].angle.y = 0;
        objects[n].angle.z = 0;
        objects[n].turn_order = 0;
        objects[n].parts = ((s8 *)object_parts)[kind];
        objects[n].root = first;
        objects[n].before = before;
        objects[n].after = *list;
        objects[n].index = i++;
        objects[n].parent = 0;
        objects[n].frame = 0;
        objects[n].sprite_flags = 0;
        objects[n].color = 0;
        objects[n].sprite_scale = 0x10000;
        objects[n].sprite_angle = 0;
        objects[n].step = 0;
        objects[n].life = 0;
        objects[n].points = 0;
        objects[n].argument = argument;
        objects[n].age = 0;
        objects[n].unknown_7A = 0;
        objects[n].hidden = 0;
        objects[n].damage = 256;
        objects[n].damage_type = 3;
        objects[n].work[0] = (objects[n].work[1] = (objects[n].work[2] = (objects[n].work[3] = 0)));
        objects[n].work[4] = (objects[n].work[5] = (objects[n].work[6] = (objects[n].work[7] = 0)));
        objects[n].work[8] = (objects[n].work[9] = (objects[n].work[10] = (objects[n].work[11] = 0)));
        objects[n].work[12] = (objects[n].work[13] = (objects[n].work[14] = (objects[n].work[15] = 0)));
        objects[n].work[16] = (objects[n].work[17] = (objects[n].work[18] = (objects[n].work[19] = 0)));
        objects[n].work[20] = (objects[n].work[21] = (objects[n].work[22] = (objects[n].work[23] = 0)));
        objects[n].work[24] = (objects[n].work[25] = (objects[n].work[26] = (objects[n].work[27] = 0)));
        objects[n].work[28] = (objects[n].work[29] = (objects[n].work[30] = (objects[n].work[31] = 0)));
        flags &= 0xFFFD;
        before = n;
    }
    objects[n].after = -1;
    return first;
}

s32 new_enemy(u8 kind, Vector *position, u16 argument, u8 the_end)
{
    s8 i, r, from;

    if (!object_parts[kind] || object_parts[kind] > free_object_count)
        return -1;
    if (the_end)
        from = free_object_count - object_parts[kind];
    else
        from = 0;
    r = init_object(kind, position, (s16)argument, &free_objects[from], (s8)object_parts[kind]);
    free_object_count -= object_parts[kind];
    if (!the_end && free_object_count) {
        from = object_parts[kind];
        for (i = 0; i < free_object_count; i++)
            free_objects[i] = free_objects[from++];
    }
    return r;
}

s32 new_flyby(u8 kind, Vector *place, u16 amount, u8 mode)
{
    s8 i, r, from;

    if (!object_parts[kind] || object_parts[kind] > free_flyby_count)
        return -1;
    if (mode)
        from = free_flyby_count - object_parts[kind];
    else
        from = 0;
    r = init_object(kind, place, (s16)amount, &free_flybys[from], (s8)object_parts[kind]);
    free_flyby_count -= object_parts[kind];
    if (!mode && free_flyby_count) {
        from = object_parts[kind];
        for (i = 0; i < free_flyby_count; i++)
            free_flybys[i] = free_flybys[from++];
    }
    return r;
}

s32 new_effect(u8 kind, Vector *place, u16 amount, u8 mode)
{
    s8 i, r, from;

    if (!object_parts[kind] || object_parts[kind] > free_effect_count)
        return -1;
    if (mode)
        from = free_effect_count - object_parts[kind];
    else
        from = 0;
    r = init_object(kind, place, (s16)amount, &free_effects[from], (s8)object_parts[kind]);
    free_effect_count -= object_parts[kind];
    if (!mode && free_effect_count) {
        from = object_parts[kind];
        for (i = 0; i < free_effect_count; i++)
            free_effects[i] = free_effects[from++];
    }
    return r;
}

s32 new_object(kind, position, argument, the_end)
    u8 kind;
    Vector *position;
    u16 argument;
    u8 the_end;
{
    if (kind <= 13)
        new_effect(kind, position, argument, the_end);
    else
        new_enemy(kind, position, argument, the_end);
}

s32 new_object_parts(kind, position, argument, the_end, how_many)
    u8 kind;
    s32 position;
    u16 argument;
    u8 the_end;
    u8 how_many;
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
    s16 flyby_kind2;
    Vector place;

    switch (flyby_state) {
    case 0:
        if (flyby_wait) {
            if (!(--flyby_wait)) {
                flyby_kind2 = slRandom() & 7;
                if (flyby_kinds[flyby_kind2].count) {
                    flyby_state++;
                    flyby_kind = flyby_kind2;
                    flybys_left = flyby_kinds[flyby_kind].count;
                    flyby_angle = player.yaw - 0x4000;
                }
            }
        } else
            flyby_wait = (slRandom() & 127) + 256;
        break;
    case 1:
        if (!(flyby_wait & 3)) {
            slPushUnitMatrix();
            slTranslate(player.position.x, player.position.y, player.position.z);
            slRotY(flyby_angle);
            product = slMulFX(0x4000000, slRandom()) - 0x2000000;
            slCalcPoint(0x6000000, slMulFX(0x1000000, slRandom()) - 0x800000, product, &place);
            slPopMatrix();
            if (place.y > -0xC80000)
                place.y = -0x2000000;
            flyby_kind2 = new_flyby(flyby_kinds[flyby_kind].kind, &place, 0, 1);
            if (flyby_kind2 >= 0)
                objects[flyby_kind2].angle.y = -0x8000 - flyby_angle;
            if (!(--flybys_left)) {
                flyby_state = 0;
                flyby_wait = -1;
            }
        }
        flyby_wait++;
        break;
    }
}

void place_objects_around(void)
{
    s32 x, z, i, j;

    if (!no_new_objects) {
        x = (s16)(((player.position.x >> 16) & 0xFE00) / 512) & 31;
        z = (s16)(((player.position.z >> 16) & 0xFE00) / 512) & 31;
        for (j = -2; j <= 2; j++) {
            for (i = -2; i <= 2; i++)
                place_objects((u16)((x + i) & 31), (u16)((z + j) & 31));
        }
    }
}
