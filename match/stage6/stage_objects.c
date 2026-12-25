/* Stage objects */
#include "stage.h"

extern Player player;
extern Object objects[112];
extern Shot shots[64];
extern u8 free_shot_count;
extern u16 strength;
extern s32 slSquart(), new_shot(), check_far(), free_object_parts(), put_on_ground(), scatter_object(), slRandom(), get_map_height();
extern s32 slCalcPoint(), slSin(), slMulFX(), slDivFX(), angles_between(), slPopMatrix(), slPushUnitMatrix(), remove_object_parts();
extern s32 sound_play_at_2(), distance_to_player(), turn_angle(), rotate_matrix(), new_object(), get_angles_to_player(), check_map();
extern s32 angles_to_vector(), slPushMatrix();
extern void slLoadTranslate(), slRotY(), add_to_vector(), slGetTranslate(), slLoadMatrix(), slTranslate();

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

void obj_giant_beam(u8 object)
{
    s16 part, size, end;
    FIXED distance;

    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x8000;
        objects[object].matrix_flags |= 1;
        objects[object].parent = objects[object].argument;
        part = object;
        for (size = 0; size < 3; size++) {
            objects[part].hit_by |= -0x7F80;
            objects[part].life = -1;
            objects[part].damage = 16;
            objects[part].damage_type = 4;
            part = objects[part].after;
        }
        part = objects[object].after;
        size = objects[part].after;
        objects[size].parent = 1;
        objects[object].shape = 0;
        objects[part].shape = 2;
        objects[size].shape = 0;
        objects[object].turn_order = 1;
        objects[object].model = 87;
        objects[part].model = 86;
        objects[size].model = 85;
        objects[object].radius = 32;
        objects[object].height = 128;
        objects[part].radius = 128;
        objects[part].height = 32;
        objects[size].radius = 32;
        objects[size].height = 128;
        objects[object].position.y = (objects[object].position.z = 0);
        objects[part].position.y = (objects[part].position.z = 0);
        objects[size].position.y = (objects[size].position.z = 0);
        objects[object].work[0] = 16;
        objects[object].work[1] = 1;
    }
    if (objects[object].age == 16)
        sound_play_at_2(21, &objects[object].position);
    part = objects[object].after;
    objects[object].angle.x += 0x1A00;
    size = objects[object].hit | objects[part].hit;
    if (size & 128) {
        distance = distance_to_player(&objects[objects[object].argument].matrix.place) - 0x780000;
        if (distance < 0x80000)
            distance = 0x80000;
        objects[object].work[0] = (u32)distance >> 16;
    }
    switch (objects[object].work[31]) {
    case 0:
        objects[object].work[0] += 16;
        objects[object].work[1]++;
        if (objects[object].work[0] > 768)
            objects[object].work[0] = 768;
        if (objects[object].work[1] > 32)
            objects[object].work[1] = 32;
        break;
    case 1:
        objects[object].hit_by &= 0x7F7F;
        objects[part].hit_by &= 0x7F7F;
        objects[object].work[1] -= 2;
        if (objects[object].work[1] > 0)
            break;
    case -1:
        free_object_parts(object);
        return;
    }
    end = objects[part].after;
    size = objects[object].work[0];
    objects[object].position.x = size + 96 << 16;
    size >>= 1;
    objects[part].position.x = -size << 16;
    objects[end].position.x = objects[part].position.x;
    objects[part].radius = size;
    objects[part].scale.x = size << 16 >> 7;
    size = objects[object].work[1];
    objects[object].radius = size;
    objects[part].height = size;
    objects[end].radius = size;
    distance = size << 11;
    objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = distance));
    objects[part].scale.y = (objects[part].scale.z = distance);
    objects[end].scale.x = (objects[end].scale.y = (objects[end].scale.z = distance));
}

void obj_hover_tank(u8 object)
{
    ANGLE angles[2];
    s32 moved = 0;
    Vector place;
    s16 gun, turn, limit;
    s32 chance;

    gun = objects[object].after;
    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7EA0;
        objects[object].hit_by |= -0x7F80;
        put_on_ground(object);
        objects[object].position.y -= 0x40000;
        objects[object].shape = 0;
        objects[object].radius = 48;
        objects[object].height = 96;
        objects[object].turn_order = 2;
        objects[object].model = 64;
        objects[object].points = 30;
        objects[object].life = 128;
        objects[object].offset.y = -0x180000;
        objects[object].work[0] = 8;
        objects[object].work[1] = 0;
        objects[gun].flags |= 64;
        objects[gun].matrix_flags |= 128;
        objects[gun].height = 96;
        objects[gun].turn_order = 7;
        objects[gun].model = 66;
        objects[gun].position.x = 0;
        objects[gun].position.y = -0x300000;
        objects[gun].position.z = 0;
        objects[gun].middle.y = 48;
        objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = 0x18000));
        objects[gun].scale.x = (objects[gun].scale.y = (objects[gun].scale.z = 0x18000));
        if (!objects[object].argument) {
            get_angles_to_player(&objects[object].position, angles);
            objects[object].angle.y = (angles[0] + 0x800) & -0x1000;
            objects[object].work[2] = objects[object].angle.y;
        }
        objects[object].age = object & 7;
        return;
    }
    if (!objects[object].argument) {
        if (!objects[object].work[4] && !(objects[object].age & 7) && slRandom() < 0x4000) {
            get_angles_to_player(&objects[object].position, angles);
            angles[0] += (s16)(slRandom() - 0x8000) >> 3;
            if (abs((s16)(angles[0] - objects[object].angle.y)) > 0x4FFF) {
                if ((s16)(angles[0] - objects[object].angle.y) >= 0)
                    angles[0] -= 0x1000;
                else
                    angles[0] += 0x1000;
                objects[object].work[2] = angles[0];
            }
        }
        moved = 0;
        angles[0] = turn_angle(objects[object].angle.y, objects[object].work[2], 384);
        if (objects[object].angle.y != angles[0]) {
            objects[object].angle.y = angles[0];
            moved = 1;
        }
        objects[object].work[4] = moved;
        angles_to_vector(objects[object].angle.y, 0, 0x80000, &objects[object].speed);
        place.x = objects[object].position.x;
        place.y = objects[object].position.y;
        place.z = objects[object].position.z;
        place.x += (objects[object].speed.x >= 0) ? (0x100000) : (-0x100000);
        if (check_map(&place))
            objects[object].speed.x = 0;
        place.x = objects[object].position.x;
        place.z += (objects[object].speed.z >= 0) ? (0x100000) : (-0x100000);
        if (check_map(&place))
            objects[object].speed.z = 0;
        place.z = objects[object].position.z;
        add_to_vector(&objects[object].position, &objects[object].speed);
    }
    if (!(objects[object].age & 3)) {
        place.x = objects[object].position.x;
        place.y = objects[object].position.y + objects[gun].position.y;
        place.z = objects[object].position.z;
        get_angles_to_player(&place, angles);
        objects[gun].work[2] = angles[0];
        objects[gun].work[3] = angles[1];
    }
    angles[0] = turn_angle(objects[gun].angle.y, objects[gun].work[2], 512);
    if (angles[0] != objects[gun].angle.y)
        objects[gun].angle.y = angles[0];
    limit = (objects[object].argument) ? (0x1000) : (-0x1000);
    turn = objects[gun].work[3] - objects[gun].angle.z;
    if (turn >= 0) {
        objects[gun].angle.z += (turn <= 768) ? (turn) : (512);
        if (objects[gun].angle.z > 0x3800)
            objects[gun].angle.z = 0x3800;
    } else {
        objects[gun].angle.z += (turn >= -768) ? (turn) : (-512);
        if (objects[gun].angle.z < limit)
            objects[gun].angle.z = limit;
    }
    if (turn)
        moved = 1;
    chance = strength >> 2;
    if (!(objects[object].age & 7) && slRandom() < chance)
        if (abs((s16)(objects[gun].angle.y - objects[gun].work[2])) < 0x800 && abs((s16)(objects[gun].angle.z - objects[gun].work[3])) < 0x800)
            if (objects[object].argument) {
                if (player.form)
                    objects[gun].work[0] = 4;
            } else
                objects[gun].work[0] = 1;
    objects[gun].offset.x = -objects[gun].work[1] << 16;
    if (objects[gun].work[1])
        objects[gun].work[1]--;
    if (!(objects[object].age & 3) && objects[gun].work[0]) {
        if (!(objects[object].hit & 256)) {
            slPushUnitMatrix();
            slLoadTranslate(objects[object].position.x, objects[object].position.y + objects[gun].position.y, objects[object].position.z);
            rotate_matrix(7, &objects[gun].angle);
            turn = (objects[object].argument) ? (0x8020) : (0x8018);
            slCalcPoint(0x400000, 0, -0x1A0000, &place);
            new_shot(5, &place, turn, objects[gun].angle.y, objects[gun].angle.z);
            slCalcPoint(0x400000, 0, 0x1A0000, &place);
            new_shot(5, &place, turn, objects[gun].angle.y, objects[gun].angle.z);
            slPopMatrix();
        }
        objects[gun].work[0]--;
        objects[gun].work[1] = 8;
    }
    if (!(objects[object].age & 3) && !(objects[object].hit & 256) && !objects[object].argument) {
        place.x = objects[object].position.x;
        place.y = 0;
        place.z = objects[object].position.z;
        gun = new_object(39, &place, 0x402, 0);
        if (gun >= 0)
            objects[gun].angle.y = objects[object].angle.y - 0x8000;
    }
    if (check_far(&objects[object].position) < 0 || check_map(&objects[object].position))
        free_object_parts(object);
    if (!objects[object].life) {
        objects[object].number = 0;
        set_parts_argument(object, 0);
        if (objects[object].hit & 0x8000)
            objects[object].argument = 128;
        scatter_object(object);
    }
}

void obj_flying_snake(u8 object)
{
    s16 parts[4][4] = {{74, 0, 16, 0}, {78, -24, -6, 0}, {79, -24, -6, 0}, {80, -24, -6, 0}};
    ANGLE angles[6];
    Vector place, tail;
    s32 value;
    s16 i, part, last;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7CA0;
        objects[object].hit_by |= -0x7F80;
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].height = 128;
        objects[object].turn_order = 7;
        objects[object].points = 15;
        objects[object].life = 32;
        part = object;
        for (i = 0; i < objects[object].parts; i++) {
            objects[part].flags |= 64;
            objects[part].matrix_flags |= 128;
            objects[part].turn_order = 7;
            objects[part].model = parts[i][0];
            objects[part].offset.x = parts[i][2] << 16;
            if (i) {
                objects[part].parent = i - 1;
                objects[part].position.x = parts[i][1] << 16;
                objects[part].radius = 64;
                objects[part].position.y = (objects[part].position.z = 0);
                objects[part].offset.y = (objects[part].offset.z = 0);
            }
            last = part;
            part = objects[part].after;
        }
        objects[object].work[30] = last;
        objects[object].work[16] = (u32)objects[object].position.x >> 16;
        objects[object].work[17] = (u32)objects[object].position.y >> 16;
        objects[object].work[18] = (u32)objects[object].position.z >> 16;
        objects[object].work[2] = objects[object].angle.y;
        angles_to_vector(objects[object].angle.y, 0, 0x180000, &objects[object].speed);
        return;
    }
    if (objects[object].age > 128)
        objects[object].work[28] = 1;
    if (!(objects[object].age & 15)) {
        value = slRandom();
        objects[object].work[4] = (value - 0x8000) * 3 >> 3;
        value = 0x1000 - (strength >> 4);
        if (objects[object].work[4] >= 0)
            objects[object].work[4] += value;
        else
            objects[object].work[4] -= value;
        value = slRandom();
        objects[object].work[5] = value - 0x8000 >> 2;
    }
    if (objects[object].age == 24 && !(objects[object].hit & 256) && player.form && strength > 0x4FFF)
        shoot_snake(&objects[object].position, objects[object].angle.y, objects[object].angle.z);
    if (!(objects[object].age & 3)) {
        if (!objects[object].work[28]) {
            place.x = player.position.x;
            place.y = player.position.y;
            place.z = player.position.z;
            if (!player.form && place.y > -0x2000000)
                place.y = -0x2000000;
            angles_between(&objects[object].position, &place, &objects[object].work[2]);
        } else
            objects[object].work[3] = 0x1800;
        objects[object].work[2] += objects[object].work[4];
        objects[object].work[3] += objects[object].work[5];
    }
    if (objects[object].angle.y != objects[object].work[2]) {
        objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], 768);
        objects[object].angle.z = turn_angle(objects[object].angle.z, objects[object].work[3], 768);
    }
    angles_to_vector(objects[object].angle.y, objects[object].angle.z, 0x140000, &objects[object].speed);
    add_to_vector(&objects[object].position, &objects[object].speed);
    i = -20;
    slPushUnitMatrix();
    slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
    rotate_matrix(7, &objects[object].angle);
    part = object;
    while ((part = objects[part].after) >= 0) {
        slTranslate(objects[part].position.x, objects[part].position.y, objects[part].position.z);
        slGetTranslate(&place);
        slPushMatrix();
        slLoadMatrix(&objects[part].matrix);
        slCalcPoint(i << 16, 0, 0, &tail);
        angles_between(&tail, &place, angles);
        slPopMatrix();
        objects[part].angle.y = angles[0];
        objects[part].angle.z = angles[1];
        rotate_matrix(7, &objects[part].angle);
        i += 4;
    }
    slPopMatrix();
    objects[object].frame = (objects[object].frame + 1) & 3;
    if (!objects[object].work[31]) {
        if (check_map(&objects[object].position))
            objects[object].life = 0;
        if (!objects[object].life || objects[object].hit & 128) {
            set_parts_argument(object, 0);
            scatter_object(object);
            new_shot(4, &objects[object].position, 0, 0, 0);
            return;
        }
    }
    if (check_far(&objects[object].position) < 0)
        free_object_parts(object);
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
