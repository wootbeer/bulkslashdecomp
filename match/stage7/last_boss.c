/* Last boss */
#include "stage.h"

typedef struct { s16 f0; } Of_talk_request;
extern Object objects[112];
extern u8 VDP2_CRAM[], free_shot_count;
extern Player player;
extern Shot shots[64];
extern s16 data_060235E6, data_06021FC4, talk_request;
extern void last_boss_act(), last_boss_move(), last_boss_start(), point_between();
extern s32 slDivFX(), slSin(), slMulFX(), slCos(), slRandom(), angles_to_vector(), check_far_shot(), check_map(), distance_to_player();
extern s32 get_angles_to_player(), sound_play_at_2(), turn_angle(), new_shot(), stop_color_fade(), start_color_fade(), say_line();

s32 step_by_4(s16 value, s16 wanted)
{
    if (value != wanted)
        if (value > wanted) {
            value -= 4;
            if (value < wanted)
                value = wanted;
        } else {
            value += 4;
            if (value > wanted)
                value = wanted;
        }
    return value;
}

void obj_last_boss(s8 object)
{
    s16 step2;

    if (objects[object].flags > 0)
        last_boss_start(object);
    else {
        last_boss_act(object);
        step2 = objects[object].step;
        if (step2 && step2 != -2)
            last_boss_move(object);
    }
}

void stop_at_last_room(Vector *from, Vector *to, Vector *put_it)
{
    s32 quotient, quotient2, quotient3, quotient4, quotient5, quotient6;

    put_it->x = to->x;
    put_it->y = to->y;
    put_it->z = to->z;
    quotient = slDivFX(put_it->x - from->x, 0x22100000 - from->x);
    if ((u32)quotient <= 0x10000)
        point_between(from, put_it, quotient, put_it);
    quotient2 = slDivFX(put_it->x - from->x, VDP2_CRAM - from->x);
    if ((u32)quotient2 <= 0x10000)
        point_between(from, put_it, quotient2, put_it);
    quotient3 = slDivFX(put_it->z - from->z, 0x1A100000 - from->z);
    if ((u32)quotient3 <= 0x10000)
        point_between(from, put_it, quotient3, put_it);
    quotient4 = slDivFX(put_it->z - from->z, 0x1DF00000 - from->z);
    if ((u32)quotient4 <= 0x10000)
        point_between(from, put_it, quotient4, put_it);
    quotient5 = slDivFX(put_it->y - from->y, -from->y);
    if ((u32)quotient5 <= 0x10000)
        point_between(from, put_it, quotient5, put_it);
    quotient6 = slDivFX(put_it->y - from->y, -0x2000000 - from->y);
    if ((u32)quotient6 <= 0x10000)
        point_between(from, put_it, quotient6, put_it);
}

void obj_last_boss_wheel(s8 object)
{
    s16 unused[2];
    s8 part, i;
    s16 angle;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7EC0;
        objects[object].hidden = -1;
        objects[object].turn_order = 7;
        objects[object].matrix_flags |= 1;
        objects[object].parent = objects[object].argument;
        object = objects[object].after;
        i = 0;
        do {
            objects[object].hit_by |= -0x7F80;
            objects[object].shape = 0;
            objects[object].radius = 24;
            angle = i << 13;
            objects[object].position.x = slMulFX(0x1000000, slSin(angle));
            objects[object].position.y = 0;
            objects[object].position.z = slMulFX(0x1000000, slCos(angle));
            objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = 0));
            objects[object].turn_order = 7;
            objects[object].angle.y = (8 - i << 13) + 0x4000;
            objects[object].angle.z = -0x2000;
            objects[object].model = 125;
            objects[object].damage = 256;
            objects[object].life = -1;
            objects[object].damage_type = 4;
            i++;
            object = objects[object].after;
        } while (object >= 0);
    } else {
        part = objects[object].after;
        while (part >= 0) {
            if (objects[part].scale.x < 0x10000) {
                objects[part].scale.x += 0x1000;
                objects[part].scale.y = (objects[part].scale.z = objects[part].scale.x);
            }
            part = objects[part].after;
        }
        objects[object].angle.y += slSin(objects[object].work[1]) * 2048 >> 16;
        objects[object].angle.z = (u32)slSin(objects[object].work[1]) >> 5;
        objects[object].work[1] += 256;
    }
}

void last_boss_bit_choose_side(s8 number)
{
    objects[number].work[2] = slRandom();
    objects[number].work[3] = slRandom();
    if (player.position.y > -0x1000000)
        objects[number].work[3] &= 0x7FFF;
    else
        objects[number].work[3] |= -0x8000;
}

void shot_last_boss_bolt(s8 shot)
{
    s16 values[2];

    if (shots[shot].flags > 0) {
        shots[shot].flags |= -32640;
        shots[shot].radius = 16;
        shots[shot].model = 577;
        shots[shot].color = 0x3900;
        shots[shot].damage = 128;
        shots[shot].sprite_scale = 0x40000;
        shots[shot].damage_type = 1;
        shots[shot].work[1] = shots[shot].argument & 255;
        sound_play_at_2(18, &shots[shot].position);
    } else {
        if (check_far_shot(&shots[shot].position) < 0)
            shots[shot].flags = 0;
        if (shots[shot].position.y > 0 || shots[shot].hit & 49280 || check_map(&shots[shot].position)) {
            shots[shot].flags &= 0x7FFF;
            shots[shot].kind = 4;
            shots[shot].argument = 4;
        }
        switch (shots[shot].step) {
        case 0:
            if (++shots[shot].frame == 2) {
                shots[shot].flags &= -129;
                shots[shot].hits |= 128;
                shots[shot].model = 129;
                shots[shot].frame = 0;
                shots[shot].turn_order = 13;
                shots[shot].step++;
            }
            break;
        case 1:
            if (distance_to_player(&shots[shot].position) <= 0x1FFFFFF) {
                shots[shot].step++;
                shots[shot].age = 0xFFFF;
                shots[shot].work[0] = 32;
            }
            break;
        case 2:
            if (shots[shot].work[0]) {
                get_angles_to_player(&shots[shot].position, values);
                shots[shot].angle.y = turn_angle(shots[shot].angle.y, values[0], 128);
                shots[shot].angle.z = turn_angle(shots[shot].angle.z, values[1], 128);
                shots[shot].work[0]--;
            }
            break;
        }
        if (shots[shot].step > 0) {
            angles_to_vector(shots[shot].angle.y, shots[shot].angle.z, shots[shot].work[1] * 0x10000, &shots[shot].speed);
            shots[shot].position.x += shots[shot].speed.x;
            shots[shot].position.y += shots[shot].speed.y;
            shots[shot].position.z += shots[shot].speed.z;
            shots[shot].angle.x += 3072;
        }
    }
}

void shoot_last_boss_snake(Vector *position, s16 yaw, s16 pitch)
{
    s16 shot, shot2, value, i;
    s32 shot3;

    if (free_shot_count > 3) {
        shot = -1;
        shot2 = -1;
        value = 0;
        for (i = 0; i <= 3; i++) {
            shot3 = shot;
            shot = new_shot(31, position, value, yaw, pitch);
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

void obj_goal_crystal(s8 object)
{
    s16 part;
    s32 distance;

    part = objects[object].after;
    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7EC0;
        objects[object].position.x = 0x2C000000;
        objects[object].position.y = -0x1400000;
        objects[object].position.z = 0x1C000000;
        objects[object].shape = 0;
        objects[object].radius = 512;
        objects[object].turn_order = 2;
        objects[object].model = 110;
        objects[part].position.z = 0;
        objects[part].position.y = 0;
        objects[part].position.x = 0;
        objects[part].turn_order = 2;
        objects[part].model = 111;
        objects[object].work[31] = start_color_fade(5, 0x16E2, 0x16E2, 8, 0, 8);
    } else {
        switch (objects[object].step) {
        case 0:
            distance = objects[object].position.x - player.position.x;
            if (distance < 0)
                distance = -distance;
            if (distance < 0x800000) {
                distance = objects[object].position.z - player.position.z;
                if (distance < 0)
                    distance = -distance;
                if (distance < 0x800000) {
                    objects[object].step++;
                    talk_request = 128;
                }
            }
            break;
        case 1:
            if (!talk_request) {
                stop_color_fade(objects[object].work[31]);
                start_color_fade(2, 1762, 0x16E2, 8, 0x8000, 4);
                objects[object].step++;
                objects[object].work[0] = 256;
                say_line(8, 1);
            }
            break;
        case 2:
            if (objects[object].work[0] && !(--objects[object].work[0]) && !data_06021FC4)
                data_060235E6 = 1;
            break;
        }
        if (objects[object].step <= 1) {
            objects[object].angle.y += 128;
            objects[part].angle.y -= 256;
            objects[part].position.y = slMulFX(0x100000, slSin(objects[object].work[1]));
            objects[object].work[1] += 512;
        }
    }
}
