/* Boss */
#include "stage.h"

typedef struct { s32 x[4]; } Block16;
extern Player player;
extern Object objects[112];
extern u8 data_06048A04[];
extern s8 object_destroyed[];
extern Shot shots[64];
extern s32 get_ground_type(), new_object(), new_shot(), slCalcPoint(), slMulFX(), clear_gauge(), draw_gauge(), slDivFX(), explode_object();
extern s32 aim_at_player(), angles_to_vector(), check_far_shot(), check_map(), sound_play_at_2(), free_object_parts();
extern s16 slAtan();
extern u32 slSquart();
extern void boss1_detach_part(), memcpy(), slLoadMatrix(), slRotX(), boss1_bend_leg();

s32 boss1_check_ahead(Vector *position, s16 yaw)
{
    s32 x, z, r;
    Vector middle, at;

    x = 0;
    z = 0;
    yaw -= 0x6000;
    if (yaw < 0)
        if (((u16)yaw >> 14) & 1)
            x = 1;
        else
            z = -1;
    else if (((u16)yaw >> 14) & 1)
        x = -1;
    else
        z = 1;
    middle.x = (position->x & 0x3E000000) + 0x1000000;
    middle.z = (position->z & 0x3E000000) + 0x1000000;
    if (z) {
        at.z = middle.z + z * 0x1480000;
        at.x = middle.x + 0xFF0000;
        r = get_ground_type(&at);
        at.x -= 0x1FE0000;
        r |= get_ground_type(&at);
    } else {
        at.x = middle.x + x * 0x1480000;
        at.z = middle.z + 0xFF0000;
        r = get_ground_type(&at);
        at.z -= 0x1FE0000;
        r |= get_ground_type(&at);
    }
    return r;
}

s32 boss1_check_sides(Vector *position, s16 yaw)
{
    s32 x, z, dx, dz, a, b, c, d;
    Vector middle, at;

    x = 0;
    z = 0;
    yaw -= 0x6000;
    if (yaw < 0)
        if (((u16)yaw >> 14) & 1)
            x = 1;
        else
            z = -1;
    else if (((u16)yaw >> 14) & 1)
        x = -1;
    else
        z = 1;
    middle.x = (position->x & 0x3E000000) + 0x1000000;
    middle.z = (position->z & 0x3E000000) + 0x1000000;
    if (z) {
        dz = 0xFF0000;
        dx = 0x1480000;
    } else {
        dz = 0x1480000;
        dx = 0xFF0000;
    }
    at.z = middle.z + dz;
    at.x = middle.x + dx;
    a = get_ground_type(&at);
    at.x -= dx * 2;
    b = get_ground_type(&at);
    at.z = middle.z - dz;
    at.x = middle.x + dx;
    c = get_ground_type(&at);
    at.x -= dx * 2;
    d = get_ground_type(&at);
    if (z)
        if (z > 0)
            a = ((c | a) ? (1) : (0)) | ((b | d) ? (2) : (0));
        else
            a = ((a | c) ? (2) : (0)) | ((b | d) ? (1) : (0));
    else if (x > 0)
        a = ((a | b) ? (2) : (0)) | ((c | d) ? (1) : (0));
    else
        a = ((b | a) ? (1) : (0)) | ((c | d) ? (2) : (0));
    return a;
}

s32 boss_side_of_player(Vector *position2, s16 yaw, s32 *distance)
{
    s32 dx, dz, x, z;

    dx = player.position.x - position2->x;
    x = ((dx >= 0) ? (dx) : (-dx)) >> 16;
    dz = player.position.z - position2->z;
    z = ((dz >= 0) ? (dz) : (-dz)) >> 16;
    *distance = slSquart(x * x + z * z);
    yaw = 0x4000 - yaw;
    yaw += slAtan(dx, dz);
    if (!((yaw + 0x2000) & 0xC000))
        yaw = 3;
    else if (yaw > 0)
        yaw = 1;
    else
        yaw = 2;
    return yaw;
}

s32 boss_side_of_player_2(Vector *place, s16 result, s32 *to)
{
    s32 dx, dz, x, z;

    dx = player.position.x - place->x;
    x = ((dx >= 0) ? (dx) : (-dx)) >> 16;
    dz = player.position.z - place->z;
    z = ((dz >= 0) ? (dz) : (-dz)) >> 16;
    *to = slSquart(x * x + z * z);
    result = 0x4000 - result;
    result += slAtan(dx, dz);
    if (!((result + 0x2000) & 0xC000))
        result = 3;
    else if (result > 0)
        result = 1;
    else
        result = 2;
    return result;
}

s32 boss1_break_part(s32 number)
{
    s16 values[7][4];
    s16 life2;
    s32 index;

    memcpy(values, data_06048A04, 56);
    if (number < 0)
        return -1;
    life2 = objects[number].life;
    if (!life2) {
        boss1_detach_part(number);
        index = objects[number].argument - 3;
        objects[number].kind = 65;
        objects[number].turn_order = values[index][0];
        objects[number].work[0] = values[index][1];
        objects[number].work[1] = values[index][2];
        objects[number].work[2] = values[index][3];
        objects[number].work[3] = 0x1000;
        objects[number].speed.z = life2;
        objects[number].speed.y = life2;
        objects[number].speed.x = life2;
        if (index <= 1)
            objects[number].speed.x = values[index][3] * 0x1000000;
        objects[number].argument = 1;
        if (index) {
            objects[number].argument = 1;
            objects[number].argument |= 128;
        }
        return -1;
    }
    return number;
}

void boss1_launch_missile(s32 number, s32 index)
{
    s16 values[2];
    s16 value[6][3] = {16, -40, -40, -16, -40, -40, 16, 0, -40, -16, 0, -40, 16, 40, -40, -16, 40, -40};

    if (!object_destroyed[0] && !object_destroyed[4]) {
        values[0] = objects[objects[number].root].angle.y;
        values[1] = -0x1000;
        slLoadMatrix(&objects[number].matrix);
        slRotX(values[1]);
        slCalcPoint(value[index][0] * 0x10000, value[index][1] * 0x10000, value[index][2] * 0x10000, &objects[number].speed);
        if (new_shot(1, &objects[number].speed, 0x2010 - index * 512, values[0] - 0x4000, -values[1]) >= 0)
            new_object(15, &objects[number].speed, 0x3000, 0);
    }
}

void boss1_keep_foot_down(s32 boss, s32 foot)
{
    s32 y, angle;

    y = objects[boss].position.y + objects[foot].position.y;
    if (y < -0x280000)
        y += 0x20000;
    if (y > -0x280000)
        y = -0x280000;
    objects[foot].position.y = y - objects[boss].position.y;
    angle = 0x2818 - objects[objects[foot].after].angle.z;
    boss1_bend_leg(foot, (s16)angle, objects[foot].angle.y);
}

void boss1_hang_leg(s32 boss, s32 foot)
{
    s32 angle;

    objects[foot].position.y = 0x1040000;
    if (objects[boss].position.y + 0x1040000 > -0x280000)
        objects[foot].position.y = -0x280000 - objects[boss].position.y;
    angle = 0x2818 - objects[objects[foot].after].angle.z;
    boss1_bend_leg(foot, (s16)angle, objects[foot].angle.y);
}

void boss1_walk_leg(s32 speed2, s32 foot, s32 frame, s32 mode)
{
    Vector unused;
    s32 n, x, y, z, unset;

    n = (mode) ? (16) : (32);
    frame++;
    frame -= n;
    objects[foot].position.z += speed2;
    if (speed2 >= 0)
        objects[foot].position.y = objects[foot].speed.y;
    else {
        x = (frame * frame * 0x10000 >> 4) - (n << 16) * 2;
        objects[foot].position.y = x + objects[foot].speed.y;
    }
    x = objects[foot].position.x >> 2;
    if (x < 0)
        x = -x;
    x = slMulFX(x, x);
    y = objects[foot].position.y - objects[foot].work[0] * 0x10000 >> 2;
    if (y < 0)
        y = -y;
    y = slMulFX(y, y);
    z = objects[foot].position.z - objects[foot].work[1] * 0x10000 >> 2;
    if (z < 0)
        z = -z;
    z = slMulFX(z, z);
    x = slSquart(x + y + z >> 12) << 16;
    boss1_bend_leg(foot, (s16)(x / 1600), unset);
}

void draw_boss1_gauge(s32 part, s32 value)
{
    struct 
{ s16 f0; s16 f2; s16 f4; u8 pad0[2]; s16 f8; u8 pad1[2]; s32 f12; } values;
    s16 life2;

    values.f0 = 10;
    values.f2 = 2;
    values.f4 = 19;
    if (value >= 0) {
        life2 = objects[part].life;
        if (life2 >= 0 && value >= life2) {
            values.f8 = 0;
            values.f12 = slDivFX(value * 0x10000, objects[part].life * 0x10000);
            draw_gauge(*((Block16 *)(&values)));
        } else
            clear_gauge(*((Block16 *)(&values)));
    } else
        clear_gauge(*((Block16 *)(&values)));
}

void obj_boss1_broken_part(u8 object)
{
    if (objects[object].flags > 0) {
        objects[object].flags |= -0x8000;
        objects[object].age = 0;
    } else if (objects[object].work[4] > 0)
        objects[object].work[4]--;
    else if (objects[object].age > 128 || objects[object].position.y >= 0) {
        objects[object].argument = 0;
        explode_object(object);
    } else {
        if (objects[object].argument && !(objects[object].age & 3))
            new_object(15, &objects[object].position, 0x3100, 0);
        objects[object].angle.x += objects[object].work[0];
        objects[object].angle.y += objects[object].work[1];
        objects[object].angle.z += objects[object].work[2];
        objects[object].speed.y += objects[object].work[3] * 4;
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
    }
}

void shot_boss1_belly_gun(u8 shot)
{
    s32 argument2;

    if (shots[shot].flags > 0) {
        shots[shot].flags |= -0x8000;
        shots[shot].hits |= 128;
        shots[shot].radius = 16;
        shots[shot].model = 116;
        shots[shot].sprite_flags = 0;
        shots[shot].turn_order = 7;
        shots[shot].scale.z = 0x18000;
        shots[shot].scale.y = 0x18000;
        shots[shot].scale.x = 0x18000;
        argument2 = (shots[shot].argument & 255) * 0x10000;
        if (!(shots[shot].argument & 0xFF00))
            aim_at_player(&shots[shot].position, argument2, &shots[shot].speed);
        else
            angles_to_vector(shots[shot].angle.y, shots[shot].angle.z, argument2, &shots[shot].speed);
        shots[shot].damage_type = 1;
        sound_play_at_2(20, &shots[shot].position);
    } else {
        if (shots[shot].hit & 0x8080 || shots[shot].position.y > 0)
            shots[shot].flags = 0;
        if (check_map(&shots[shot].position))
            shots[shot].flags = 0;
        shots[shot].position.x += shots[shot].speed.x;
        shots[shot].position.y += shots[shot].speed.y;
        shots[shot].position.z += shots[shot].speed.z;
        if (check_far_shot(&shots[shot].position) < 0)
            shots[shot].flags = 0;
    }
}

void shot_unused_17(u8 shot)
{
    free_object_parts(shot);
}
