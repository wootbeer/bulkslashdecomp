/* Boss */
#include "stage.h"

typedef struct { u16 f0; } Of_strength;
extern s32 slCos(), slDivFX(), slMulFX(), sound_play_2();
extern Object objects[112];
extern Of_strength strength;
extern u8 WORK_RAM_LOW[];
extern Shot shots[64];
extern s32 slRandom(), angles_to_vector(), check_far(), free_object_parts(), get_angles_to_player(), new_shot(), sound_play_at_2(), check_map();
extern s32 distance_to_player(), turn_angle();

void detach_part(s8 number)
{
    s8 object, parent2;
    s16 y2, z2;

    object = objects[number].before;
    parent2 = objects[number].parent;
    y2 = objects[number].angle.y;
    z2 = objects[number].angle.z;
    while (object >= 0) {
        if (objects[object].index == parent2) {
            y2 += objects[object].angle.y;
            z2 += objects[object].angle.z;
            parent2 = objects[object].parent;
        }
        object = objects[object].before;
    }
    objects[number].angle.y = y2;
    objects[number].angle.z = z2;
    objects[number].position.x = objects[number].matrix.place.x;
    objects[number].position.y = objects[number].matrix.place.y;
    objects[number].position.z = objects[number].matrix.place.z;
}

void obj_boss_ember(s8 object)
{
    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8080;
        objects[object].shape = 0;
        objects[object].radius = 0;
        objects[object].position.x += slRandom() * 8 - 0x40000;
        objects[object].position.y += (slRandom() << 3) - 0x40000;
        objects[object].position.z += (slRandom() << 3) - 0x40000;
        objects[object].model = 969;
        objects[object].color = 0x3CC0;
        objects[object].sprite_flags = 0;
        objects[object].sprite_scale = 0x20000;
        objects[object].speed.y = 0x40000;
    } else {
        objects[object].position.y += objects[object].speed.y;
        if (!(objects[object].age & 1) && ++objects[object].frame == 4)
            objects[object].flags = 0;
        objects[object].sprite_angle += 2048;
    }
}

void obj_boss_orb(s8 object)
{
    u8 values[4];
    s16 step2;
    s32 x2, x3;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7EC0;
        objects[object].hit_by |= -32640;
        objects[object].shape = 0;
        objects[object].radius = 16;
        objects[object].turn_order = 7;
        objects[object].model = 108;
        objects[object].damage = 256;
        objects[object].damage_type = 0;
        objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = 0x20000));
        objects[object].life = -1;
        objects[object].work[0] = (slRandom() & 31) + 16;
        objects[object].work[1] = 8;
        objects[object].work[2] = 3;
        sound_play_at_2(18, &objects[object].position);
    } else if ((s8)objects[object].hit < 0 || objects[object].position.y > 0) {
        if (strength.f0 > 0x7FFF)
            new_shot(4, &objects[object].position, 0, 0, 0);
        free_object_parts(object);
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        step2 = objects[object].step;
        switch (step2) {
        case 0:
            x2 = objects[object].scale.x;
            if (x2 <= 0x7FFFF)
                objects[object].scale.x = x2 + 0x10000;
            if (objects[object].work[1] <= 7)
                objects[object].work[1]++;
            if (!objects[object].work[0])
                objects[object].step++;
            else
                objects[object].work[0]--;
            break;
        case 1:
            x3 = objects[object].scale.x;
            if (x3 > 0x20000)
                objects[object].scale.x = x3 - 0x10000;
            if (objects[object].work[1] > 0 && !(--objects[object].work[1]))
                if (!(--objects[object].work[2])) {
                    objects[object].hit_by &= 0x7F7F;
                    objects[object].step = 3;
                } else {
                    objects[object].step++;
                    objects[object].work[0] = 16;
                }
            break;
        case 2:
            if (!objects[object].work[0]) {
                if (objects[object].work[3])
                    get_angles_to_player(&objects[object].position, &objects[object].angle.y);
                else {
                    objects[object].angle.y = slRandom();
                    objects[object].angle.z = slRandom();
                    objects[object].work[3]++;
                }
                objects[object].step = 0;
                objects[object].work[0] = (slRandom() & 31) + 16;
                objects[object].work[1] = 0;
            } else {
                objects[object].hit |= 1;
                objects[object].work[0]--;
            }
            break;
        case 3:
            objects[object].scale.x -= 0x2000;
            objects[object].scale.y = (objects[object].scale.z = objects[object].scale.x);
            if (objects[object].scale.x <= 0)
                free_object_parts(object);
            break;
        }
        angles_to_vector(objects[object].angle.y, objects[object].angle.z, objects[object].work[1] * 0x40000, &objects[object].speed);
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
    }
}

void obj_boss_beam(s8 object)
{
    Vector unused;
    s8 end;
    s32 length;

    end = objects[object].after;
    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8000;
        objects[object].hit_by |= 0x8080;
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].turn_order = 13;
        objects[object].model = 122;
        objects[object].damage = 512;
        objects[object].life = -1;
        objects[object].damage_type = 1;
        objects[object].scale.y = 0;
        objects[object].scale.z = 0;
        objects[object].angle.z = -0x2000;
        objects[object].work[0] = 0;
        objects[end].hit_by |= 0x8080;
        objects[end].position.x = 0x200000;
        objects[end].position.y = 0;
        objects[end].position.z = 0;
        objects[end].shape = 2;
        objects[end].radius = 0;
        objects[end].height = 32;
        objects[end].turn_order = 0;
        objects[end].model = 121;
        objects[end].damage = 512;
        objects[end].life = -1;
        objects[end].damage_type = 1;
        objects[end].scale.y = 0;
        objects[end].scale.z = 0;
        sound_play_2(21);
    } else {
        if (objects[object].work[0] <= 7) {
            objects[object].work[0]++;
            objects[object].scale.y = objects[object].work[0] * 0x2000;
            objects[object].scale.z = objects[object].work[0] * 0x2000;
            objects[end].scale.y = objects[object].work[0] * 0x2000;
            objects[end].scale.z = objects[object].work[0] * 0x2000;
        }
        objects[object].frame ^= 2;
        objects[end].frame ^= 2;
        objects[object].angle.x += 1024;
        length = objects[object].position.y;
        length = slDivFX(slCos((s16)(objects[object].angle.z - 0x4000)), length);
        length = (length >= 0) ? (length) : (-length);
        length = slMulFX(length, objects[object].work[0] << 16) / 8;
        objects[end].scale.x = slDivFX(0x400000, length);
        objects[end].radius = (length >> 16) / 2;
        objects[end].position.x = objects[end].radius << 16;
    }
}

void shot_boss_missile(s8 shot)
{
    s16 values[2];
    s16 step2;

    if (shots[shot].flags > 0) {
        shots[shot].flags |= -32640;
        shots[shot].radius = 64;
        shots[shot].model = 577;
        shots[shot].color = 0x3900;
        shots[shot].sprite_scale = 0x40000;
        shots[shot].turn_order = 13;
        shots[shot].damage = 256;
        shots[shot].damage_type = 4;
        shots[shot].work[0] = 0;
        shots[shot].work[1] = shots[shot].argument & 255;
        sound_play_at_2(30, &shots[shot].position);
    } else if (shots[shot].step > 0 && (shots[shot].position.y > 0 || check_map(&shots[shot].position) || shots[shot].hit & 0x8080)) {
        shots[shot].flags &= 0x7FFF;
        shots[shot].kind = 4;
        shots[shot].argument = 4;
    } else {
        switch (shots[shot].step) {
        case 0:
            if (++shots[shot].frame == 2) {
                shots[shot].flags &= -129;
                shots[shot].hits |= 128;
                shots[shot].model = 120;
                shots[shot].frame = 0;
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
                shots[shot].angle.y = turn_angle(shots[shot].angle.y, values[0], 256);
                shots[shot].angle.z = turn_angle(shots[shot].angle.z, values[1], 256);
                shots[shot].work[0]--;
            }
            break;
        }
        step2 = shots[shot].step;
        if (step2 && step2 > 0) {
            angles_to_vector(shots[shot].angle.y, shots[shot].angle.z, shots[shot].work[1] * 0x10000, &shots[shot].speed);
            shots[shot].position.x += shots[shot].speed.x;
            shots[shot].position.y += shots[shot].speed.y;
            shots[shot].position.z += shots[shot].speed.z;
        }
        shots[shot].angle.x += 3072;
    }
}
