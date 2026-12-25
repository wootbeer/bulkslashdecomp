/* Boss */
#include "stage.h"

typedef struct { u16 f0; } Of_strength;
typedef struct { s32 x[4]; } Block16;
extern s16 frame_count;
extern Player player;
extern Object objects[112];
extern Of_strength strength;
extern s8 object_destroyed[];
extern u8 data_06048A04[];
extern Shot shots[64];
extern s32 *data_060941D8;
extern s32 get_ground_type(), slRandom(), new_shot(), new_object(), angles_to_player(), angles_between(), slCalcPoint(), clear_gauge();
extern s32 draw_gauge(), slDivFX(), explode_object(), aim_at_player(), angles_to_vector(), check_far_shot(), check_map(), sound_play_at_2();
extern s32 free_object_parts(), sound_play(), slSin(), slMulFX(), slCos();
extern void boss1_detach_part(), slLoadMatrix(), memcpy(), slRotX(), boss1_bend_leg();

s32 boss1_check_ahead(position, yaw)
    Vector *position;
    s16 yaw;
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

s32 boss1_check_sides(position, yaw)
    Vector *position;
    s16 yaw;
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

s32 boss1_turret(number)
    s32 number;
{
    ANGLE angles[2];
    s32 chance, step, turn;
    s16 root;

    if (number < 0)
        return -1;
    if (!objects[number].life) {
        boss1_detach_part(number);
        objects[number].kind = 65;
        objects[number].work[1] = 0x1000;
        objects[number].work[0] = (objects[number].work[2] = 0);
        objects[number].work[3] = 0x4000;
        objects[number].speed.y = -0xC0000;
        objects[number].speed.x = (slRandom() - 0x8000) * 8;
        objects[number].speed.z = (slRandom() - 0x8000) * 8;
        objects[number].argument = 0;
        new_object(15, &objects[number].position, 256, 0);
        return -1;
    }
    if (!object_destroyed[4]) {
        if (!((frame_count + objects[number].work[0]) & 3)) {
            angles_to_player(&objects[number].matrix.place, angles);
            objects[number].work[1] = angles[0];
            objects[number].work[2] = angles[1];
            if (!object_destroyed[0] && strength.f0 > 0x2000) {
                chance = (strength.f0 >> 4) + 0x1400;
                if (!player.form)
                    chance = (u32)chance >> 4;
                if (slRandom() < chance && !(objects[number].hit & 256))
                    objects[number].work[4] = (player.form) ? (24) : (16);
            }
        }
        if (objects[number].work[4]) {
            if (!(objects[number].work[4] & 1) && !(objects[number].hit & 256))
                new_shot(18, &objects[number].matrix.place, 0x8018, objects[number].angle.y, objects[number].angle.z);
            objects[number].work[4]--;
        }
    } else {
        root = objects[number].root;
        if (!(objects[root].age & 7)) {
            angles_between(&objects[number].matrix.place, &objects[root].position, angles);
            objects[number].work[1] = angles[0] - 0x8000;
            objects[number].work[2] = angles[1];
        }
        objects[number].work[4] = 0;
    }
    step = (strength.f0 >> 8) + 192;
    turn = objects[number].work[1];
    turn = (s16)(turn - objects[number].angle.y);
    if (turn >= 0)
        objects[number].angle.y += (turn > step) ? (step) : (turn);
    else
        objects[number].angle.y += (turn < -step) ? (-step) : (turn);
    turn = objects[number].work[2];
    turn = (s16)(turn - objects[number].angle.z);
    if (turn >= 0) {
        objects[number].angle.z += (turn > step) ? (step) : (turn);
        if (objects[number].angle.z > 0x3000)
            objects[number].angle.z = 0x3000;
    } else {
        objects[number].angle.z += (turn < -step) ? (-step) : (turn);
        if (objects[number].angle.z < -0x1000)
            objects[number].angle.z = -0x1000;
    }
    return (s16)number;
}

void boss1_belly_gun(number)
    s32 number;
{
    ANGLE angles[2];
    s16 yaw, pitch, turn;

    if (number < 0)
        return;
    if (!object_destroyed[0] && !object_destroyed[4]) {
        if (!objects[number].unknown_7A) {
            if (!((frame_count + 7) & 3)) {
                angles_to_player(&objects[number].matrix.place, angles);
                objects[number].work[1] = angles[0];
                objects[number].work[2] = angles[1];
                if (slRandom() < 0x800)
                    objects[number].unknown_7A = (strength.f0 >> 12) + 16;
            }
        } else {
            if (!(objects[number].unknown_7A & 1)) {
                slLoadMatrix(&objects[number].matrix);
                slCalcPoint(0, 0x1E0000, -0x480000, &objects[number].speed);
                angles[0] = objects[number].work[0];
                angles[1] = 0;
                yaw = (slRandom() & 0x7FF) - 0x400;
                pitch = (slRandom() & 0x7FF) - 0x400;
                turn = (strength.f0 >> 12) + 20;
                new_shot(16, &objects[number].speed, turn | 0x8000, angles[0] + yaw, angles[1] + pitch);
            }
            if (!(--objects[number].unknown_7A))
                objects[number].work[4] = 16;
        }
        yaw = objects[number].work[1];
        pitch = yaw - objects[number].work[0];
        if (pitch >= 0)
            objects[number].work[0] += (pitch > 256) ? (256) : (pitch);
        else
            objects[number].work[0] += (pitch < -256) ? (-256) : (pitch);
    }
    pitch = objects[number].root;
    objects[number].angle.y = objects[number].work[0] - objects[pitch].angle.y + 0x4000;
}

void boss1_detach_part(s32 number)
{
    s32 before, after, i, root, index;

    after = objects[number].after;
    before = objects[number].before;
    objects[after].before = before;
    objects[before].after = after;
    root = objects[number].root;
    i = root;
    index = objects[number].index;
    do {
        if (objects[i].index >= index)
            objects[i].index--;
        if (objects[i].parent >= index)
            objects[i].parent--;
        objects[i].parts--;
        i = objects[i].after;
    } while (i >= 0);
    objects[number].flags = (objects[number].flags & 131) | 3;
    objects[number].parent = 0;
    objects[number].index = 0;
    objects[number].root = number;
    objects[number].before = -1;
    objects[number].after = -1;
    objects[number].parts = 1;
    objects[number].position.x = objects[number].matrix.place.x;
    objects[number].position.y = objects[number].matrix.place.y;
    objects[number].position.z = objects[number].matrix.place.z;
    if (!(objects[number].matrix_flags & 128)) {
        objects[number].matrix_flags |= 128;
        objects[number].angle.x += objects[root].angle.x;
        objects[number].angle.y += objects[root].angle.y;
        objects[number].angle.z += objects[root].angle.z;
    }
    if (objects[root].work[26] > 0) {
        objects[root].work[26]--;
        objects[number].work[4] = 0;
    } else
        objects[number].work[4] = slRandom() & 15;
}

s32 boss1_break_part(number)
    s32 number;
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

void boss1_launch_missile(number, index)
    s32 number;
    s32 index;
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

void boss1_hang_leg(boss, foot)
    s32 boss;
    s32 foot;
{
    s32 angle;

    objects[foot].position.y = 0x1040000;
    if (objects[boss].position.y + 0x1040000 > -0x280000)
        objects[foot].position.y = -0x280000 - objects[boss].position.y;
    angle = 0x2818 - objects[objects[foot].after].angle.z;
    boss1_bend_leg(foot, (s16)angle, objects[foot].angle.y);
}

void draw_boss1_gauge(part, value)
    s32 part;
    s32 value;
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

void shot_boss1_turret(u8 number)
{
    s32 speed;

    if (shots[number].flags > 0) {
        shots[number].flags |= 0x8080;
        shots[number].hits |= 128;
        shots[number].damage = 128;
        shots[number].radius = 16;
        shots[number].sprite_scale = 0x20000;
        shots[number].model = 573;
        shots[number].color = 0x3900;
        shots[number].sprite_flags = 0;
        shots[number].turn_order = 13;
        shots[number].angle.x = slRandom();
        shots[number].scale.x = 0x18000;
        shots[number].scale.y = (shots[number].scale.z = 0x30000);
        speed = 0x300000;
        if (!(shots[number].argument & 0xFF00))
            aim_at_player(&shots[number].position, speed, &shots[number].speed);
        else
            angles_to_vector(shots[number].angle.y, shots[number].angle.z, speed, &shots[number].speed);
        sound_play_at_2(30, &shots[number].position);
    }
    switch (shots[number].step) {
    case 0:
        if (++shots[number].frame > 2) {
            shots[number].flags &= ~128;
            shots[number].model = 117;
            shots[number].frame = 0;
            shots[number].position.x += shots[number].speed.x;
            shots[number].position.y += shots[number].speed.y;
            shots[number].position.z += shots[number].speed.z;
            shots[number].step++;
        }
        break;
    case 1:
        shots[number].position.x += shots[number].speed.x;
        shots[number].position.y += shots[number].speed.y;
        shots[number].position.z += shots[number].speed.z;
        break;
    }
    if (shots[number].hit & 0x8080 || shots[number].position.y > 0)
        shots[number].flags = 0;
    if (check_map(&shots[number].position))
        shots[number].flags = 0;
    if (!shots[number].flags)
        new_object(15, &shots[number].position, 0x3000, 0, 0);
    else if (check_far_shot(&shots[number].position) < 0)
        shots[number].flags = 0;
}

void obj_boss1_light_pillar(s8 number)
{
    s32 *light;
    s16 i, angle, part;
    s32 height, size, turn, step, end;
    Vector center, place;

    light = data_060941D8;
    if (objects[number].flags > 0) {
        objects[number].flags |= 0x8000;
        size = 0;
        part = number;
        for (i = 0; i < 8; i++) {
            objects[part].matrix_flags |= 0x8080;
            objects[part].shape = 0;
            objects[part].radius = 256;
            objects[part].turn_order = 2;
            objects[part].model = 118;
            objects[part].angle.y = slRandom();
            objects[part].scale.y = -0x10000;
            objects[part].hidden = 1;
            objects[part].speed.y = size;
            size -= 0x800000;
            part = objects[part].after;
        }
        objects[number].work[16] = part;
        size = 0;
        for (i = 0; i < 7; i++) {
            objects[part].matrix_flags |= 0x8080;
            objects[part].shape = 0;
            objects[part].radius = 256;
            objects[part].turn_order = 2;
            objects[part].angle.z = -0x4000;
            objects[part].model = 120;
            objects[part].frame = 1;
            objects[part].scale.y = 0x40000;
            objects[part].scale.x = (objects[part].scale.z = 0);
            objects[part].position.y = size;
            size -= 0x800000;
            objects[part].hidden = 1;
            part = objects[part].after;
        }
        objects[part].matrix_flags |= 0x8080;
        objects[part].shape = 0;
        objects[part].radius = 256;
        objects[part].turn_order = 2;
        objects[part].angle.z = -0x4000;
        objects[part].model = 122;
        objects[part].scale.y = 0x40000;
        objects[part].scale.x = (objects[part].scale.z = 0);
        objects[part].position.y = size;
        objects[part].hidden = 1;
        objects[number].work[0] = 0;
        light[3] = 0;
    }
    if (objects[number].step < 2) {
        part = number;
        for (i = 0; i < 8; i++) {
            objects[part].speed.y -= 0xC0000;
            objects[part].speed.y |= 0xFC000000;
            height = objects[part].speed.y;
            if (height > -0x800000) {
                objects[part].scale.y = height >> 6;
                objects[part].position.y = objects[part].speed.y;
            } else {
                objects[part].scale.y = -0x20000;
                objects[part].position.y = objects[part].speed.y;
                height = objects[part].speed.y;
                if (height < -0x3800000) {
                    objects[part].scale.y = -(height + 0x4000000) >> 6;
                    objects[part].position.y = -0x3800000;
                }
            }
            part = objects[part].after;
        }
    }
    switch (objects[number].step) {
    case 0:
        if (objects[number].work[0] < 32) {
            objects[number].work[0]++;
            light[3] = objects[number].work[0];
        }
        if (objects[number].age == 36) {
            objects[number].step++;
            objects[number].age = 0;
            sound_play(21);
        }
        if (!(objects[number].age & 1)) {
            part = number;
            for (i = 0; i < 8; i++) {
                if (objects[part].hidden) {
                    objects[part].hidden = 0;
                    break;
                }
                part = objects[part].after;
            }
        }
        break;
    case 1:
        part = objects[number].work[16];
        size = objects[part].scale.x;
        if (size < 0x40000)
            size += 0x4000;
        angle = (objects[part].angle.y += 0x1000);
        for (i = 0; i < 8; i++) {
            objects[part].scale.x = (objects[part].scale.z = size);
            objects[part].angle.y = angle;
            objects[part].hidden = 0;
            part = objects[part].after;
        }
        if (objects[number].age == 32) {
            objects[number].step++;
            objects[number].age = 0;
            objects[number].work[2] = 1;
            part = number;
            for (i = 0; i < 8; i++) {
                objects[part].hidden = 1;
                part = objects[part].after;
            }
            objects[number].hit_by = 0x8080;
            objects[number].position.y = -0x1E00000;
            objects[number].life = 0;
            objects[number].damage = 512;
            objects[number].shape = 1;
            objects[number].radius = 0;
            objects[number].height = 480;
            objects[number].damage_type = 4;
        }
        break;
    case 2:
        part = objects[number].work[16];
        size = objects[part].scale.x;
        if (objects[number].age > 8 && size > 0)
            size -= 0x4000;
        angle = (objects[part].angle.y += 0x1000);
        for (i = 0; i < 8; i++) {
            objects[part].scale.x = (objects[part].scale.z = size);
            objects[part].frame = 0;
            objects[part].angle.y = angle;
            part = objects[part].after;
        }
        objects[number].life = -1;
        objects[number].radius = size >> 11;
        if (objects[number].age > 32) {
            objects[number].hit_by &= 0x7F7F;
            objects[number].life = 0;
            objects[number].step++;
            part = objects[number].work[16];
            for (i = 0; i < 8; i++) {
                objects[part].hidden = 1;
                part = objects[part].after;
            }
        }
        break;
    case 3:
        angle = (strength.f0 >> 9) + 96;
        if (objects[number].work[2] >= angle)
            free_object_parts(number);
        break;
    }
    if (objects[number].work[2]) {
        if (!(objects[number].work[2] & 3)) {
            center.x = objects[number].position.x;
            center.z = objects[number].position.z;
            if (objects[number].work[2]) {
                step = 0x20000 / (objects[number].work[2] >> 2);
                turn = slRandom();
            } else {
                turn = 0;
                step = 0x10000;
            }
            for (end = turn + 0x10000; turn < end; turn += step) {
                place.x = slMulFX(slCos((s16)turn), objects[number].work[2] << 19) + center.x;
                place.z = slMulFX(slSin((s16)turn), objects[number].work[2] << 19) + center.z;
                place.y = -0x80000;
                if (!check_map(&place) && !check_far_shot(&place)) {
                    if (objects[number].work[2]) {
                        place.y = slRandom() - 0x8000 << 8;
                        if (place.y < 0)
                            place.y -= 0x400000;
                        else
                            place.y = 0;
                    } else
                        place.y = 0;
                    new_shot(4, &place, 10, 0, 0);
                }
            }
        }
        objects[number].work[2]++;
    }
}
