/* Boss */
#include "stage.h"

extern Object objects[112];
extern s16 boss_pose_angles[][27], frame_count;
extern FIXED boss_pose_places[][24];
extern Shot shots[64];
extern u16 strength;
extern s32 clear_gauge(), draw_gauge(), slDivFX(), slMulFX(), angles_to_player(), new_object(), explode_object(), free_object_parts(), slAtan();
extern s32 slSquart(), get_map_height(), angles_to_vector(), new_shot(), slRandom(), check_far(), check_map(), distance_to_player();
extern s32 get_angles_to_player(), turn_angle();
extern void cut_part();

void draw_boss_gauge(object, value)
    s32 object;
    s32 value;
{
    struct { s16 f0; s16 f2; s16 f4; u8 pad0[2]; s16 f8; u8 pad1[2]; s32 f12; } values;

    values.f0 = 10;
    values.f2 = 2;
    values.f4 = 19;
    if (value >= 0) {
        values.f8 = 0;
        values.f12 = slDivFX(value * 0x10000, objects[object].life * 0x10000);
        draw_gauge(*((Block16 *)(&values)));
    } else
        clear_gauge(*((Block16 *)(&values)));
}

void boss_set_pose(object, pose)
    s32 object;
    s32 pose;
{
    FIXED *place;
    s16 *angle;
    s32 i;

    objects[object].work[16] = pose;
    objects[object].work[17] = (objects[object].work[20] = (objects[object].work[21] = -1));
    object = objects[object].work[0];
    place = boss_pose_places[pose];
    angle = boss_pose_angles[pose];
    for (i = 0; i <= 8; i++) {
        if (i) {
            objects[object].position.x = *(place++);
            objects[object].position.y = -(*(place++));
            objects[object].position.z = -(*(place++));
        }
        objects[object].angle.x = -(*(angle++));
        objects[object].angle.y = *(angle++);
        objects[object].angle.z = *(angle++);
        object = objects[object].after;
    }
}

void boss_keep_pose(object)
    s32 object;
{
    s32 i;

    object = objects[object].work[0];
    for (i = 0; i <= 8; i++) {
        if (i) {
            objects[object].speed.x = objects[object].position.x;
            objects[object].speed.y = objects[object].position.y;
            objects[object].speed.z = objects[object].position.z;
        }
        objects[object].work[24] = objects[object].angle.x;
        objects[object].work[25] = objects[object].angle.y;
        objects[object].work[26] = objects[object].angle.z;
        object = objects[object].after;
    }
}

void boss_blend_pose(s32 object, s32 pose, s32 part)
{
    FIXED *place;
    s16 *angle;
    s32 i, old;

    object = objects[object].work[0];
    part = 0x10000 - part;
    part = 0x10000 - slMulFX(part, part);
    place = boss_pose_places[pose];
    angle = boss_pose_angles[pose];
    for (i = 0; i <= 8; i++) {
        if (i) {
            old = objects[object].speed.x;
            objects[object].position.x = slMulFX(*(place++) - old, part) + old;
            old = objects[object].speed.y;
            objects[object].position.y = slMulFX(-(*(place++)) - old, part) + old;
            old = objects[object].speed.z;
            objects[object].position.z = slMulFX(-(*(place++)) - old, part) + old;
        }
        old = objects[object].work[24];
        objects[object].angle.x = slMulFX(-(*(angle++)) - old, part) + old;
        old = objects[object].work[25];
        objects[object].angle.y = slMulFX(*(angle++) - old, part) + old;
        old = objects[object].work[26];
        objects[object].angle.z = slMulFX(*(angle++) - old, part) + old;
        object = objects[object].after;
    }
}

void boss_pose_task(number)
    s32 number;
{
    if ((objects[number].work[16] | objects[number].work[17]) >= 0) {
        if (!objects[number].work[17])
            boss_keep_pose(number);
        objects[number].work[17] += objects[number].work[18];
        if (objects[number].work[17] > 0x1000)
            objects[number].work[17] = 0x1000;
        boss_blend_pose(number, objects[number].work[16], objects[number].work[17] * 16);
        if (objects[number].work[17] == 0x1000)
            if (objects[number].work[20] >= 0) {
                objects[number].work[16] = objects[number].work[20];
                objects[number].work[17] = 0;
                if (objects[number].work[21] > 0)
                    objects[number].work[18] = objects[number].work[21];
                objects[number].work[20] = -1;
                objects[number].work[21] = -1;
            } else {
                boss_keep_pose(number);
                objects[number].work[17] = -1;
            }
    }
}

void boss_clear_pose(number)
    s32 number;
{
    objects[number].work[17] = (objects[number].work[18] = 0);
    objects[number].work[20] = (objects[number].work[21] = -1);
}

void boss_turn_head(object)
    s32 object;
{
    s16 yaw, pitch, before;
    s32 turn;

    yaw = objects[object].angle.y;
    pitch = objects[object].angle.z;
    object = objects[object].work[1];
    if (!(frame_count & 7))
        angles_to_player(&objects[object].matrix.place, &objects[object].work[8]);
    turn = objects[object].work[8] - yaw;
    turn = (s16)(turn - objects[object].angle.y);
    if (turn >= 0) {
        before = objects[object].angle.y;
        objects[object].angle.y = (turn <= 512) ? (before + turn) : (before + 512);
        if (objects[object].angle.y > 0x4000)
            objects[object].angle.y = 0x4000;
    } else {
        before = objects[object].angle.y;
        objects[object].angle.y = (turn >= -512) ? (before + turn) : (before - 512);
        if (objects[object].angle.y < -0x4000)
            objects[object].angle.y = -0x4000;
    }
    turn = objects[object].work[9] - pitch - objects[object].angle.z;
    if (turn >= 0) {
        before = objects[object].angle.z;
        objects[object].angle.z = (turn <= 512) ? (before + turn) : (before + 512);
        if (objects[object].angle.z > 0x2000)
            objects[object].angle.z = 0x2000;
    } else {
        before = objects[object].angle.z;
        objects[object].angle.z = (turn >= -512) ? (before + turn) : (before - 512);
        if (objects[object].angle.z < -0x1000)
            objects[object].angle.z = -0x1000;
    }
}

void step_two_angles(ANGLE *angles, ANGLE *wanted, s16 limit)
{
    s32 turn;

    turn = wanted[0];
    turn = (s16)(turn - angles[0]);
    if (turn >= 0)
        angles[0] += (turn > limit) ? (limit) : (turn);
    else
        angles[0] += (turn < -limit) ? (-limit) : (turn);
    turn = wanted[1] - angles[1];
    if (turn >= 0) {
        angles[1] += (turn > limit) ? (limit) : (turn);
        if (angles[1] > 0x2000)
            angles[1] = 0x2000;
    } else {
        angles[1] += (turn < -limit) ? (-limit) : (turn);
        if (angles[1] < -0x2000)
            angles[1] = -0x2000;
    }
}

void boss_fire_part(s32 part, s32 side, s32 step)
{
    s32 shot, speed;

    if (part >= 0)
        if (!step) {
            shot = new_object(70, &objects[part].matrix.place, 96, 0);
            if (shot >= 0) {
                objects[shot].work[0] = part;
                objects[shot].work[1] = side;
            }
            objects[part].unknown_7A = 0;
        } else {
            speed = (side) ? (0x10000) : (-0x10000);
            if (objects[part].unknown_7A <= 63)
                objects[part].position.z += speed;
            else if (objects[part].unknown_7A >= 128 && objects[part].unknown_7A <= 191)
                objects[part].position.z -= speed;
            objects[part].unknown_7A++;
        }
}

s32 boss_lose_part(object, part)
    s32 object;
    s32 part;
{
    s16 turns[3][4] = {{3, 0, 0, 512}, {1, 256, 0, 0}, {1, -256, 0, 0}};
    s32 side;

    if (part >= 0 && !objects[part].life) {
        cut_part(part);
        side = objects[part].work[0] - 8;
        *(objects[object].work + objects[part].work[0]) = -1;
        objects[part].kind = 65;
        objects[part].turn_order = turns[side][0];
        objects[part].angle.x = turns[side][1];
        objects[part].angle.y = turns[side][2];
        objects[part].angle.z = turns[side][3];
        objects[part].work[3] = 0x1000;
        part = -1;
    }
    return part;
}

void boss_explode_parts(s32 number)
{
    s32 object;
    s8 next;

    object = objects[number].work[2];
    do {
        next = objects[object].after;
        cut_part(object);
        objects[object].argument = 0x2000;
        explode_object(object);
        object = next;
    } while (next >= 0);
    objects[number].work[2] = (objects[number].work[3] = -1);
}

void free_boss_objects(void)
{
    s32 i;

    for (i = 0; i <= 111; i++) {
        if (objects[i].flags && objects[i].kind > 67)
            free_object_parts(i);
    }
}

void boss3_angles_between(Vector *from, Vector *place, ANGLE *to)
{
    s32 y;

    *to = slAtan(place->x - from->x, place->z - from->z);
    y = place->y - from->y;
    to[1] = -slAtan(slSquart((place->x - from->x >> 16) * (place->x - from->x >> 16) + (place->z - from->z >> 16) * (place->z - from->z >> 16)) << 16, y);
}

void vector_to_roll_pitch(Vector *place, s16 *to)
{
    s32 x2;

    *to = -slAtan(place->y, place->z);
    x2 = place->x;
    to[1] = -slAtan(slSquart((place->y >> 16) * (place->y >> 16) + (place->z >> 16) * (place->z >> 16)) * 0x10000, x2);
}

void obj_boss_falling_part(u8 object)
{
    s32 weight;

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8000;
        objects[object].age = 0;
    } else if (objects[object].work[4] > 0)
        objects[object].work[4]--;
    else if (objects[object].age > 128 || objects[object].position.y >= 0) {
        objects[object].argument = 0;
        explode_object(object);
    } else {
        if (objects[object].argument && !(objects[object].age & 3))
            new_object(15, &objects[object].position, 0x3100, 0);
        weight = objects[object].work[3];
        objects[object].speed.y += weight * 4;
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
    }
}

void obj_boss_pillars(u8 object)
{
    s16 part, value, height;
    s32 scale, size;
    Vector place;

    if (objects[object].flags >= 0) {
        objects[object].flags |= 0x8000;
        value = 0;
        part = object;
        do {
            objects[part].matrix_flags |= 0x8080;
            objects[part].hit_by |= 0x8080;
            objects[part].turn_order = 2;
            objects[part].shape = 1;
            objects[part].life = -1;
            objects[part].damage = 256;
            objects[part].position.y = 0;
            objects[part].radius = 96;
            objects[part].height = 0;
            objects[part].model = 105;
            objects[part].scale.y = 1024;
            objects[part].scale.x = (objects[part].scale.z = 0x20000);
            objects[part].angle.y = (objects[part].work[0] = value);
            value += 0x2000;
        } while ((part = objects[part].after) >= 0);
        objects[object].speed.x = objects[object].position.x;
        objects[object].speed.y = objects[object].position.y;
        objects[object].speed.z = objects[object].position.z;
    }
    part = object;
    switch (objects[object].step) {
    case 0:
        scale = objects[part].scale.y;
        if (scale <= 0x1FFFF)
            scale += 0x1000;
        size = slMulFX(0xE00000, scale);
        do {
            objects[part].scale.y = scale;
            objects[part].height = (u32)size >> 16;
            objects[part].offset.y = size;
        } while ((part = objects[part].after) >= 0);
        if (objects[object].age > 64) {
            objects[object].step++;
            objects[object].age = 0;
        }
        break;
    case 1:
        scale = objects[object].scale.x - 0x1000;
        size = slMulFX(0x300000, scale);
        do {
            objects[part].scale.x = (objects[part].scale.z = scale);
            objects[part].radius = (u32)size >> 16;
        } while ((part = objects[part].after) >= 0);
        if (scale <= 1023)
            objects[object].age = 0xFFFF;
        break;
    }
    objects[object].work[1] += 8;
    part = object;
    do {
        objects[part].work[0] += 512;
        angles_to_vector(objects[part].work[0], 0, objects[object].work[1] << 16, &place);
        objects[part].position.x = objects[object].speed.x + place.x;
        objects[part].position.z = objects[object].speed.z + place.z;
        objects[part].angle.y += 0x1000;
        height = get_map_height(&objects[part].position);
        scale = (height & 0x7F00) >> 4;
        scale += (height & 127) << 4;
        scale <<= 16;
        objects[part].position.y = -(scale + objects[part].offset.y);
    } while ((part = objects[part].after) >= 0);
    if (objects[object].age == 0xFFFF)
        free_object_parts(object);
    if (!objects[object].life)
        free_object_parts(object);
}

void obj_boss_pod(u8 object)
{
    Vector unused;
    s32 i, angle;

    if (objects[object].flags >= 0) {
        objects[object].flags |= 0x8040;
        objects[object].hit_by |= 0x8000;
        objects[object].turn_order = 13;
        objects[object].shape = 0;
        objects[object].life = 192;
        objects[object].points = 30;
        objects[object].radius = 32;
        objects[object].height = 120;
        objects[object].model = 111;
        objects[object].unknown_7A = 0;
    }
    if (!objects[object].life)
        objects[object].work[15] = 1;
    switch (objects[object].step) {
    case 0:
        if (!objects[object].unknown_7A) {
            objects[object].age = 0;
            objects[object].unknown_7A++;
        }
        i = objects[object].work[0];
        objects[object].position.x = objects[i].matrix.place.x;
        objects[object].position.y = objects[i].matrix.place.y;
        objects[object].position.z = objects[i].matrix.place.z;
        i = objects[i].root;
        objects[object].angle.y = objects[i].angle.y;
        objects[object].angle.z = objects[i].angle.z;
        if (objects[object].age > objects[object].argument) {
            objects[object].step++;
            objects[object].unknown_7A = 0;
        }
        break;
    case 1:
        if (!objects[object].unknown_7A) {
            objects[object].age = 0;
            objects[object].unknown_7A++;
        }
        angles_to_vector(objects[object].angle.y, objects[object].angle.z, 0x100000, &objects[object].speed);
        if (objects[object].angle.z <= 0x3FFF) {
            objects[object].angle.z += 256;
            if (objects[object].angle.z > 0x4000)
                objects[object].angle.z = 0x4000;
        }
        if (objects[object].work[1])
            i = 256;
        else
            i = -256;
        objects[object].angle.y += i;
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        if (objects[object].age > 40) {
            objects[object].step++;
            objects[object].unknown_7A = 0;
        }
        break;
    case 2:
        if (!objects[object].unknown_7A) {
            objects[object].age = 0;
            objects[object].unknown_7A++;
        }
        objects[object].angle.x += 0x1000;
        if (!(objects[object].age & 7)) {
            angle = slRandom();
            new_shot(1, &objects[object].position, 0x1808, angle, slRandom());
        }
        if (objects[object].age > 128)
            objects[object].work[15] = 1;
        break;
    }
    if (objects[object].work[15]) {
        objects[object].argument = 256;
        explode_object(object);
    }
}

void shot_boss_missile(u8 shot)
{
    s32 value, reach;

    if (shots[shot].flags > 0) {
        shots[shot].flags |= 0x8000;
        shots[shot].hits |= 128;
        shots[shot].radius = 32;
        shots[shot].model = 112;
        shots[shot].turn_order = 7;
        shots[shot].damage_type = 6;
        shots[shot].age = 0;
    }
    if (shots[shot].age <= 35) {
        if (shots[shot].age > 1 && !(shots[shot].age & 1)) {
            get_angles_to_player(&shots[shot].position, (s16 *)(&shots[shot]) + 49);
            value = (strength >> 7) + 64;
            shots[shot].angle.y = turn_angle(shots[shot].angle.y, shots[shot].work[2], value);
            shots[shot].angle.z = turn_angle(shots[shot].angle.z, shots[shot].work[3], value);
        }
        reach = 0x200000;
        angles_to_vector(shots[shot].angle.y, shots[shot].angle.z, reach, &shots[shot].speed);
    }
    shots[shot].position.x += shots[shot].speed.x;
    shots[shot].position.y += shots[shot].speed.y;
    shots[shot].position.z += shots[shot].speed.z;
    value = 0;
    reach = distance_to_player(&shots[shot].position);
    if (reach <= 0x7FFFFF && slRandom() <= 0x3FFF)
        value = 1;
    if (shots[shot].hit & 0x8080 || shots[shot].position.y > 0)
        value = 1;
    if (check_map(&shots[shot].position))
        value = 1;
    if (value) {
        shots[shot].flags = 1;
        shots[shot].kind = 4;
        shots[shot].argument = 4;
    }
    if (check_far(&shots[shot].position) < 0)
        shots[shot].flags = 0;
}
