/* Boss */
#include "stage.h"

extern Object objects[112];
extern Player player;
extern s8 object_destroyed[], boss4_tentacles_off;
extern Shot shots[64];
extern u32 slSquart();
extern void memset(), slGetTranslate(), slGetMatrix();
extern s32 slDivFX(), slMulFX(), rotate_matrix(), slPopMatrix(), slPushUnitMatrix(), slTranslate(), new_object(), angles_to_vector(), check_far();
extern s32 free_object_parts(), slRandom(), angles_of_vector(), boss4_gun_raise(), explode_object(), free_later_parts(), get_angles_to_player();
extern s32 new_shot(), slCos(), slSin(), turn_angle(), slow_down_y(), sound_play_at_2(), remove_object_part(), check_map();

s32 boss4_range(number)
    s8 number;
{
    s16 dx, dz;
    s32 distance2, result;

    dx = objects[number].position.x - player.position.x >> 16;
    dz = objects[number].position.z - player.position.z >> 16;
    distance2 = slSquart(dx * dx + dz * dz) * 0x10000;
    if (distance2 <= 0x7FFFFFF)
        result = 0;
    else if (distance2 <= 0xBFFFFFF)
        result = 1;
    else
        result = 2;
    return result;
}

void boss4_change_shape(object, shape, time)
    s8 object;
    s32 shape;
    s32 time;
{
    s16 places[2][16][3] = {{{0, 0, 0}, {493, 81, 0}, {531, -1, 0}, {-150, -318, 0}, {-238, 70, -447}, {-238, 70, 447}, {269, 0, -56}, {269, 0, 56}, {-49, -55, -283}, {-49, -56, 283}, {-49, 55, -283}, {-49, 54, 283}, {112, -176, 64}, {112, 176, 64}, {112, -176, -64}, {112, 176, -64}}, {{0, 0, 0}, {340, 342, 0}, {362, -262, 0}, {-36, -318, 0}, {-238, -8, -447}, {-238, -4, 447}, {124, 0, -149}, {124, 0, 154}, {-49, -55, -283}, {-49, -56, 283}, {-49, 55, -283}, {-49, 54, 283}, {-67, -268, 64}, {-67, 274, 64}, {-67, -274, -64}, {-67, 274, -64}}};
    s16 angles[2][16][3] = {{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {-0x51C7, 0, 0}, {0x51C7, 0, 0}, {0x51C7, 0, 0}, {-0x51C7, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}}};
    s32 old, i;
    FIXED left;

    left = slDivFX(0x200000, time << 16);
    left = 0x10000 - slMulFX(0x10000 - left, 0x10000 - left);
    old = shape ^ 1;
    i = 0;
    do {
        if (!objects[object].work[28] && objects[object].index) {
            objects[object].position.x = places[shape][i][0] + (slMulFX(left, places[old][i][0] - places[shape][i][0] << 16) >> 16) << 16 >> 1;
            objects[object].position.y = places[shape][i][1] + (slMulFX(left, places[old][i][1] - places[shape][i][1] << 16) >> 16) << 16 >> 1;
            objects[object].position.z = places[shape][i][2] + (slMulFX(left, places[old][i][2] - places[shape][i][2] << 16) >> 16) << 16 >> 1;
            objects[object].angle.x = angles[shape][i][0] + (slMulFX(left, angles[old][i][0] - angles[shape][i][0] << 16) >> 16);
            objects[object].angle.y = angles[shape][i][1] + (slMulFX(left, angles[old][i][1] - angles[shape][i][1] << 16) >> 16);
            objects[object].angle.z = angles[shape][i][2] + (slMulFX(left, angles[old][i][2] - angles[shape][i][2] << 16) >> 16);
        }
        i++;
        object = objects[object].after;
    } while (object >= 0);
}

void boss4_part_place(object, place)
    s8 object;
    Vector *place;
{
    s16 offsets[16][3];
    u8 part;

    memset(offsets, 0, 96);
    offsets[6][0] = -256;
    offsets[7][0] = -256;
    part = objects[object].index;
    slPushUnitMatrix();
    slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
    rotate_matrix(objects[object].turn_order, (s16 *)(&objects[object]) + 44);
    slTranslate(offsets[part][0] << 16, offsets[part][1] << 16, offsets[part][2] << 16);
    slGetTranslate(place);
    slPopMatrix();
}

s32 boss4_launch(number, kind, position, argument, the_end)
    s8 number;
    u8 kind;
    s32 position;
    u16 argument;
    u8 the_end;
{
    s8 object;

    object = new_object(kind, position, argument, the_end);
    if (object >= 0) {
        objects[object].angle.x = objects[number].angle.x;
        objects[object].angle.y = objects[number].angle.y;
        objects[object].angle.z = objects[number].angle.z;
    }
}

void boss4_light_colors(object)
    s32 object;
{
    s16 *light_colors = (s16 *) 0x25C0E1C0;
    s16 colors[32][4] = {-1, 0x8000, 0x8000, 0x8000, 0xEF7B, 0x8C63, 0x8000, 0x8000, 0xDEF7, 0x9CE7, 0x8000, 0x8000, 0xCE73, 0xAD6B, 0x8000, 0x8000, 0xBDEF, 0xBDEF, 0x8000, 0x8000, 0xAD6B, 0xCE73, 0x8000, 0x8000, 0x9CE7, 0xDEF7, 0x8000, 0x8000, 0x8C63, 0xEF7B, 0x8000, 0x8000, 0x8000, -1, 0x8000, 0x8000, 0x8000, 0xEF7B, 0x8C63, 0x8000, 0x8000, 0xDEF7, 0x9CE7, 0x8000, 0x8000, 0xCE73, 0xAD6B, 0x8000, 0x8000, 0xBDEF, 0xBDEF, 0x8000, 0x8000, 0xAD6B, 0xCE73, 0x8000, 0x8000, 0x9CE7, 0xDEF7, 0x8000, 0x8000, 0x8C63, 0xEF7B, 0x8000, 0x8000, 0x8000, -1, 0x8000, 0x8000, 0x8000, 0xEF7B, 0x8C63, 0x8000, 0x8000, 0xDEF7, 0x9CE7, 0x8000, 0x8000, 0xCE73, 0xAD6B, 0x8000, 0x8000, 0xBDEF, 0xBDEF, 0x8000, 0x8000, 0xAD6B, 0xCE73, 0x8000, 0x8000, 0x9CE7, 0xDEF7, 0x8000, 0x8000, 0x8C63, 0xEF7B, 0x8000, 0x8000, 0x8000, -1, 0x8C63, 0x8000, 0x8000, 0xEF7B, 0x9CE7, 0x8000, 0x8000, 0xDEF7, 0xAD6B, 0x8000, 0x8000, 0xCE73, 0xBDEF, 0x8000, 0x8000, 0xBDEF, 0xCE73, 0x8000, 0x8000, 0xAD6B, 0xDEF7, 0x8000, 0x8000, 0x9CE7, 0xEF7B, 0x8000, 0x8000, 0x8C63};

    light_colors[0] = colors[object][0];
    light_colors[1] = colors[object][1];
    light_colors[2] = colors[object][2];
    light_colors[3] = colors[object][3];
}

void obj_fire_trail(s8 object)
{
    s32 i, speed, part;

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8000;
        objects[object].hit_by = 0;
        objects[object].position.x += slMulFX(slRandom(), objects[object].work[3] * 0x20000) - (objects[object].work[3] << 16);
        objects[object].position.y += slMulFX(slRandom(), objects[object].work[4] * 0x20000) - (objects[object].work[4] << 16);
        objects[object].position.z += slMulFX(slRandom(), objects[object].work[5] * 0x20000) - (objects[object].work[5] << 16);
        objects[object].work[8] = objects[object].position.y + 0x400000 >> 16;
        for (i = 0, part = object; part >= 0; part = objects[part].after) {
            objects[part].flags |= 128;
            if (i) {
                objects[part].matrix_flags |= 0x8000;
                objects[part].position.x = objects[object].position.x;
                objects[part].position.y = objects[object].position.y;
                objects[part].position.z = objects[object].position.z;
            }
            objects[part].turn_order = 7;
            objects[part].model = 512;
            objects[part].frame = i;
            objects[part].color = 0x3900;
            if (objects[object].argument >= 0)
                objects[part].sprite_scale = 0x18000;
            i++;
        }
        speed = (objects[object].argument & 255) ? ((objects[object].argument & 255) << 16) : (0x100000);
        angles_to_vector(slRandom(), 0x3000, speed, &objects[object].speed);
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        part = object;
        while (objects[part].after >= 0)
            part = objects[part].after;
        i = objects[part].before;
        while (i >= 0) {
            objects[part].position.x = objects[i].position.x;
            objects[part].position.y = objects[i].position.y;
            objects[part].position.z = objects[i].position.z;
            part = i;
            i = objects[i].before;
        }
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        objects[object].speed.y += 0x20000;
        for (part = object, i = 0; part >= 0; part = objects[part].after) {
            if (!objects[part].hidden) {
                if (objects[part].position.y > objects[object].work[8] << 16)
                    objects[part].hidden = -1;
                i++;
            }
        }
        if (!i)
            free_object_parts(object);
    }
}

void obj_boss4_jet(s8 object)
{
    s8 boss;

    boss = objects[object].argument;
    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8040;
        objects[object].shape = 2;
        objects[object].radius = 512;
        objects[object].turn_order = 6;
        objects[object].model = 133;
        objects[object].life = -1;
        objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = 0));
        objects[object].speed.x = objects[object].position.x - objects[boss].position.x;
        objects[object].speed.y = objects[object].position.y - objects[boss].position.y;
        objects[object].speed.z = objects[object].position.z - objects[boss].position.z;
    } else {
        objects[object].position.x = objects[boss].position.x + objects[object].speed.x;
        objects[object].position.y = objects[boss].position.y + objects[object].speed.y;
        objects[object].position.z = objects[boss].position.z + objects[object].speed.z;
        objects[object].angle.y = objects[boss].angle.y;
        objects[object].angle.z = objects[boss].angle.z;
        if (objects[object].work[0] <= 31)
            objects[object].work[0]++;
        if (!(objects[object].age & 1))
            objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = objects[object].work[0] << 10));
        else
            objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = (objects[object].work[0] << 10) + (objects[object].work[0] << 8)));
        objects[object].offset.x = slMulFX(-0x1510000, objects[object].scale.x);
        objects[object].angle.x += 0x2000;
    }
}

void obj_boss4_big_beam(s8 object)
{
    s32 unused[4];
    s8 end, boss;

    end = objects[object].after;
    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8000;
        objects[object].hit_by |= 0x8080;
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].turn_order = 13;
        objects[object].model = 134;
        objects[object].life = -1;
        objects[object].damage = 256;
        objects[object].damage_type = 1;
        objects[object].scale.y = (objects[object].scale.z = 0);
        objects[object].work[0] = 0;
        objects[end].hit_by |= 0x8080;
        objects[end].position.x = 0x800000;
        objects[end].position.y = 0;
        objects[end].position.z = 0;
        objects[end].shape = 2;
        objects[end].radius = 0;
        objects[end].height = 32;
        objects[end].turn_order = 0;
        objects[end].model = 135;
        objects[end].life = -1;
        objects[end].damage_type = 1;
        objects[end].scale.y = (objects[end].scale.z = 0);
    }
    boss = objects[object].argument;
    slPushUnitMatrix();
    slTranslate(objects[boss].position.x, objects[boss].position.y, objects[boss].position.z);
    rotate_matrix(objects[boss].turn_order, &objects[boss].angle);
    slTranslate(0x2000000, 0x200000, 0);
    slGetTranslate(&objects[object].position);
    slPopMatrix();
    objects[object].angle.y = objects[boss].angle.y;
    switch (objects[object].step) {
    case 0:
        objects[object].work[1]++;
        if (objects[object].work[1] == 8) {
            objects[object].step++;
            objects[object].work[0] = 128;
        }
        break;
    case 1:
        objects[object].work[0]--;
        if (!objects[object].work[0])
            objects[object].step++;
        break;
    case 2:
        objects[object].work[1]--;
        if (!objects[object].work[1]) {
            objects[boss].work[27] = -1;
            free_object_parts(object);
            return;
        }
        break;
    }
    objects[object].scale.y = (objects[object].scale.z = objects[object].work[1] << 13);
    objects[end].scale.y = (objects[end].scale.z = objects[object].work[1] << 13);
    objects[object].radius = (objects[end].height = (u32)slMulFX(0x800000, objects[object].scale.y) >> 16);
    objects[end].scale.x = objects[object].work[1] << 16;
    objects[end].radius = objects[object].work[1] << 23 >> 16;
    objects[end].position.x = objects[end].radius << 16;
    objects[object].frame ^= 2;
    objects[end].frame ^= 2;
    objects[object].angle.x += 1024;
}

void obj_boss4_turret(s8 object)
{
    s16 angles[2];
    s8 gun;
    Vector place;
    Matrix matrix;
    s32 yaw, pitch;

    gun = objects[object].after;
    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8060;
        objects[object].matrix_flags |= 129;
        objects[object].hit_by |= 0x8880;
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].turn_order = 4;
        objects[object].model = 138;
        objects[object].points = 30;
        objects[object].life = 256;
        boss4_gun_raise(object, -0x1E0000);
        objects[gun].flags |= 64;
        objects[gun].turn_order = 3;
        objects[gun].model = 139;
        objects[gun].position.x = 0;
        objects[gun].position.y = 0;
        objects[gun].position.z = 0;
    } else {
        if (check_far(&objects[object].matrix.place) < 0)
            free_object_parts(object);
        if ((objects[(s8)objects[object].argument].work[16] >> objects[object].work[31]) & 1)
            objects[object].life = 0;
        if (!(objects[object].age & 3)) {
            get_angles_to_player(&objects[object].matrix.place, angles);
            yaw = slMulFX(angles[0] << 16, slCos((s16)(-objects[object].angle.x))) + slMulFX(angles[1] << 16, slSin((s16)(-objects[object].angle.x))) >> 16;
            pitch = -slMulFX(angles[0] << 16, slSin((s16)(-objects[object].angle.x))) + slMulFX(angles[1] << 16, slCos((s16)(-objects[object].angle.x))) >> 16;
            objects[object].work[2] = yaw;
            objects[object].work[3] = pitch;
        }
        objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], 512);
        objects[gun].angle.z = turn_angle(objects[gun].angle.z, objects[object].work[3], 512);
        if (!object_destroyed[0] && !(objects[object].age & 15) && slRandom() <= 4095) {
            slPushUnitMatrix();
            slTranslate(objects[object].matrix.place.x, objects[object].matrix.place.y, objects[object].matrix.place.z);
            rotate_matrix(objects[object].turn_order, &objects[object].angle);
            rotate_matrix(objects[gun].turn_order, &objects[gun].angle);
            slTranslate(0x680000, 0, 0);
            slGetTranslate(&place);
            slGetMatrix(&matrix);
            angles_of_vector(&matrix, angles);
            new_shot(5, &place, 0x8018, angles[0], angles[1]);
            slPopMatrix();
        }
        if (!objects[object].life) {
            free_later_parts(object, 1);
            objects[object].number = 0;
            objects[object].argument = 0x8008;
            objects[object].sprite_scale = 0x30000;
            explode_object(object);
        }
    }
}

void obj_boss4_turret_2(s8 object)
{
    s16 angles[2];
    s8 gun;
    Vector place;
    Matrix matrix;
    s32 yaw, pitch;

    gun = objects[object].after;
    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8060;
        objects[object].matrix_flags |= 129;
        objects[object].hit_by |= 0x8880;
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].turn_order = 4;
        objects[object].model = 140;
        objects[object].points = 30;
        objects[object].life = 256;
        boss4_gun_raise(object, -0x200000);
        objects[gun].flags |= 64;
        objects[gun].turn_order = 3;
        objects[gun].model = 141;
        objects[gun].position.x = 0;
        objects[gun].position.y = 0;
        objects[gun].position.z = 0;
    } else {
        if (check_far(&objects[object].matrix.place) < 0)
            free_object_parts(object);
        if ((objects[(s8)objects[object].argument].work[16] >> objects[object].work[31]) & 1)
            objects[object].life = 0;
        if (!(objects[object].age & 3)) {
            get_angles_to_player(&objects[object].matrix.place, angles);
            yaw = slMulFX(angles[0] << 16, slCos((s16)(-objects[object].angle.x))) + slMulFX(angles[1] << 16, slSin((s16)(-objects[object].angle.x))) >> 16;
            pitch = -slMulFX(angles[0] << 16, slSin((s16)(-objects[object].angle.x))) + slMulFX(angles[1] << 16, slCos((s16)(-objects[object].angle.x))) >> 16;
            objects[object].work[2] = yaw;
            objects[object].work[3] = pitch;
        }
        objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], 512);
        objects[gun].angle.z = turn_angle(objects[gun].angle.z, objects[object].work[3], 512);
        if (!object_destroyed[0] && !(objects[object].age & 15) && slRandom() <= 4095) {
            slPushUnitMatrix();
            slTranslate(objects[object].matrix.place.x, objects[object].matrix.place.y, objects[object].matrix.place.z);
            rotate_matrix(objects[object].turn_order, &objects[object].angle);
            rotate_matrix(objects[gun].turn_order, &objects[gun].angle);
            slTranslate(0x400000, 0, 0);
            slGetTranslate(&place);
            slGetMatrix(&matrix);
            angles_of_vector(&matrix, angles);
            new_shot(5, &place, 0x8018, angles[0], angles[1]);
            slPopMatrix();
        }
        if (!objects[object].life) {
            free_later_parts(object, 1);
            objects[object].number = 0;
            objects[object].argument = 0x8008;
            objects[object].sprite_scale = 0x30000;
            explode_object(object);
        }
    }
}

void obj_boss4_missile(s8 object)
{
    s16 angles[2];

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8040;
        objects[object].hit_by |= 0x8080;
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].turn_order = 7;
        objects[object].model = 143;
        objects[object].points = 5;
        objects[object].life = 16;
        objects[object].damage = 64;
        objects[object].speed.y = 0x100000;
        objects[object].work[0] = 16;
        objects[object].work[5] = 3;
        sound_play_at_2(30, &objects[object].position);
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        switch (objects[object].step) {
        case 0:
            slow_down_y(object, 0x8000);
            objects[object].work[0]--;
            if (!objects[object].work[0]) {
                objects[object].step++;
                objects[object].work[0] = 64;
                objects[object].work[1] = 1;
            }
            break;
        case 1:
            objects[object].work[1]--;
            if (!objects[object].work[1]) {
                get_angles_to_player(&objects[object].position, angles);
                objects[object].work[2] = angles[0];
                objects[object].work[3] = angles[1];
                objects[object].work[4] = (slRandom() & 15) + 32;
                objects[object].step++;
            }
            angles_to_vector(objects[object].angle.y, objects[object].angle.z, objects[object].work[1] * 0x20000, &objects[object].speed);
            break;
        case 2:
            objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], 1024);
            objects[object].angle.z = turn_angle(objects[object].angle.z, objects[object].work[3], 1024);
            if (objects[object].work[1] <= 7)
                objects[object].work[1]++;
            angles_to_vector(objects[object].angle.y, objects[object].angle.z, objects[object].work[1] * 0x20000, &objects[object].speed);
            objects[object].work[0]--;
            objects[object].work[4]--;
            if (!objects[object].work[4]) {
                objects[object].work[5]--;
                if (objects[object].work[5])
                    objects[object].step = 1;
                else
                    objects[object].step = -1;
            }
            break;
        }
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        if (!objects[object].life) {
            objects[object].argument = 0xA000;
            objects[object].sprite_scale = 0x20000;
            explode_object(object);
        }
    }
}

void obj_boss4_torpedo(s8 object)
{
    Vector unused;
    s16 flame;

    flame = objects[object].after;
    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8340;
        objects[object].hit_by |= 0x8080;
        objects[object].shape = 2;
        objects[object].radius = 72;
        objects[object].height = 24;
        objects[object].turn_order = 2;
        objects[object].model = 132;
        objects[object].points = 5;
        objects[object].damage = 256;
        objects[object].life = 16;
        objects[object].damage_type = 2;
        objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = 0x8000));
        objects[flame].position.x = -0x480000;
        objects[flame].position.z = 0;
        objects[flame].position.y = 0;
        objects[flame].shape = 0;
        objects[flame].radius = 512;
        objects[flame].turn_order = 1;
        objects[flame].model = 133;
        objects[flame].scale.x = (objects[flame].scale.y = (objects[flame].scale.z = 0));
        objects[object].work[0] = (slRandom() & 15) + 64;
        objects[object].work[1] = 0;
        objects[object].work[2] = 0;
        sound_play_at_2(22, &objects[object].position);
    } else {
        if (objects[object].work[1] <= 31) {
            objects[object].work[1]++;
            angles_to_vector(objects[object].angle.y, objects[object].angle.z, objects[object].work[1] * 0x20000, &objects[object].speed);
        }
        if (!(--objects[object].work[0]) || (s8)objects[object].hit < 0) {
            new_shot(4, &objects[object].position, 12, 0, 0);
            free_object_parts(object);
        } else {
            if (objects[object].work[2] <= 15)
                objects[object].work[2]++;
            if (!(objects[object].age & 1))
                objects[flame].scale.x = (objects[flame].scale.y = (objects[flame].scale.z = objects[object].work[2] << 10));
            else
                objects[flame].scale.x = (objects[flame].scale.y = (objects[flame].scale.z = (objects[object].work[2] << 10) + (objects[object].work[2] << 8)));
            objects[flame].offset.x = slMulFX(-0x1510000, objects[flame].scale.x);
            objects[flame].angle.x += 0x2000;
            objects[object].position.x += objects[object].speed.x;
            objects[object].position.y += objects[object].speed.y;
            objects[object].position.z += objects[object].speed.z;
            if (!objects[object].life) {
                objects[object].argument = 0x8000;
                objects[object].sprite_scale = 0xA0000;
                free_later_parts(object, 1);
                explode_object(object);
            }
        }
    }
}

void obj_boss4_spinner(s8 object)
{
    s16 values[2];
    s16 step2, z2;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7CC0;
        objects[object].hit_by |= -32640;
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].turn_order = 7;
        objects[object].model = 142;
        objects[object].points = 5;
        objects[object].life = 16;
        objects[object].damage = 64;
        objects[object].speed.y = -0x100000;
        objects[object].work[0] = 16;
        sound_play_at_2(29, &objects[object].position);
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        step2 = objects[object].step;
        switch (step2) {
        case 0:
            slow_down_y(object, 0x8000);
            objects[object].work[0]--;
            z2 = objects[object].work[0];
            if (!z2) {
                objects[object].step++;
                objects[object].work[0] = 16;
                objects[object].speed.z = z2;
                objects[object].speed.y = z2;
                objects[object].speed.x = z2;
            }
            break;
        case 1:
            objects[object].angle.y += 0x1800;
            objects[object].work[0]--;
            if (!objects[object].work[0]) {
                objects[object].step++;
                objects[object].work[0] = 64;
                objects[object].work[1] = 1;
                get_angles_to_player(&objects[object].position, values);
                objects[object].angle.y = values[0];
                objects[object].angle.z = values[1];
            }
            break;
        case 2:
            if (objects[object].work[1] <= 15) {
                objects[object].work[1]++;
                angles_to_vector(objects[object].angle.y, objects[object].angle.z, objects[object].work[1] * 0x20000, &objects[object].speed);
            }
            break;
        case 3:
            if (!(objects[object].work[0] & 1))
                objects[object].sprite_scale = 0x20000;
            else
                objects[object].sprite_scale = 0x28000;
            objects[object].work[0]--;
            if (!objects[object].work[0])
                free_object_parts(object);
            break;
        }
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        if (objects[object].step != 3 && (s8)objects[object].hit < 0) {
            objects[object].flags |= 128;
            objects[object].hit_by &= 0x7F7F;
            objects[object].model = 512;
            objects[object].sprite_flags = 0;
            objects[object].color = 256;
            objects[object].sprite_scale = 0x20000;
            objects[object].step = 3;
            objects[object].work[0] = 7;
            objects[object].age = 0;
            objects[object].speed.z = 0;
            objects[object].speed.y = 0;
            objects[object].speed.x = 0;
        }
        if (!objects[object].life) {
            objects[object].argument = -0x6000;
            objects[object].sprite_scale = 0x20000;
            explode_object(object);
        }
    }
}

void obj_boss4_tentacle(s8 object)
{
    s16 angles[2];
    s32 i, part, last;

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8040;
        objects[object].matrix_flags |= 1;
        i = 0;
        part = object;
        angles[0] = slRandom();
        angles[1] = slRandom();
        while (part >= 0) {
            objects[part].hit_by |= 0x8080;
            objects[part].middle.x = -46;
            if (i) {
                objects[part].matrix_flags |= 128;
                objects[part].position.x = 0;
                objects[part].position.y = 0;
                objects[part].position.z = 0;
            }
            objects[part].shape = 0;
            objects[part].radius = 24;
            objects[part].turn_order = 7;
            if (objects[part].after >= 0)
                objects[part].model = 144;
            else
                objects[part].model = 145;
            i++;
            objects[part].life = -1;
            objects[part].work[8] = angles[0];
            objects[part].work[9] = angles[1];
            angles[0] += 0x2000;
            angles[1] += 0x2000;
            last = part;
            part = objects[part].after;
        }
        objects[object].work[0] = 4;
        objects[object].work[1] = 1;
        objects[object].work[16] = last;
    } else {
        if (boss4_tentacles_off)
            objects[object].life = 0;
        switch (objects[object].step) {
        case 0:
            part = object;
            for (i = 0; i < objects[object].work[1]; i++)
                part = objects[part].after;
            objects[object].work[0]--;
            objects[part].position.x = slMulFX(0x5C0000, 4 - objects[object].work[0] << 14);
            part = objects[part].after;
            while (part >= 0) {
                objects[part].parent = objects[object].work[1];
                part = objects[part].after;
            }
            if (!objects[object].work[0]) {
                objects[object].work[0] = 4;
                objects[object].work[1]++;
                if (objects[object].work[1] == 6)
                    objects[object].step++;
            }
            break;
        case 1:
            if (!(objects[object].age & 7) && slRandom() <= 0x3332) {
                angles_of_vector(&objects[objects[object].work[16]].matrix, angles);
                new_shot(31, &objects[objects[object].work[16]].matrix.place, 0, angles[0], angles[1]);
            }
            break;
        default:
            if (!(objects[object].age & 3)) {
                part = remove_object_part(object, objects[object].work[0]);
                objects[part].argument = 0xA000;
                objects[part].sprite_scale = 0x40000;
                explode_object(part);
                objects[object].work[0]--;
            }
            break;
        }
        if (objects[object].step >= 0) {
            part = object;
            for (i = 0; i < objects[object].work[1]; i++) {
                get_angles_to_player(&objects[part].matrix.place, angles);
                objects[part].work[6] = turn_angle(objects[part].work[6], angles[0], 128);
                objects[part].work[7] = turn_angle(objects[part].work[7], angles[1], 128);
                objects[part].angle.y = (slSin(objects[part].work[8]) >> 3) + objects[part].work[6];
                objects[part].angle.z = (slSin(objects[part].work[9]) >> 3) + objects[part].work[7];
                if (objects[object].position.z >= 0)
                    objects[part].work[8] -= 512;
                else
                    objects[part].work[8] += 512;
                objects[part].work[9] += 512;
                part = objects[part].after;
            }
        }
        if (!objects[object].life && objects[object].step >= 0) {
            objects[object].step = -1;
            objects[object].work[0] = 5;
        }
    }
}

void obj_shot_flash(s8 object)
{
    Vector unused;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7CC0;
        objects[object].shape = 0;
        objects[object].radius = 512;
        objects[object].turn_order = 7;
        objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = 0x80000));
        objects[object].model = 19;
    }
    objects[object].scale.x -= 0x8000;
    objects[object].scale.y = (objects[object].scale.z = objects[object].scale.x);
    if (objects[object].scale.x < 0)
        free_object_parts(object);
    objects[object].angle.y += 0x1800;
    objects[object].angle.z += 3072;
}

void shot_snake_laser(s8 shot)
{
    s16 unused[2];
    s16 hit, part, before;

    if (shots[shot].flags > 0) {
        shots[shot].flags |= 0x8000;
        shots[shot].hits |= 128;
        shots[shot].radius = 36;
        shots[shot].damage = 64;
        shots[shot].turn_order = 7;
        shots[shot].model = shots[shot].argument + 88;
        shots[shot].damage_type = 1;
        shots[shot].damage = 256;
        sound_play_at_2(19, &shots[shot].position);
        angles_to_vector(shots[shot].angle.y, shots[shot].angle.z, 0x300000, &shots[shot].speed);
    } else if (!shots[shot].argument) {
        hit = shots[shot].hit;
        part = shots[shot].work[5];
        before = shots[part].work[6];
        while (before >= 0) {
            shots[part].position.x = shots[before].position.x;
            shots[part].position.y = shots[before].position.y;
            shots[part].position.z = shots[before].position.z;
            shots[part].angle.y = shots[before].angle.y;
            shots[part].angle.z = shots[before].angle.z;
            hit |= shots[part].hit;
            part = before;
            before = shots[part].work[6];
        }
        if (check_far(&shots[shot].position) < 0 || hit & 0xC080 || check_map(&shots[shot].position)) {
            part = shot;
            do {
                shots[part].flags = 0;
                part = shots[part].work[7];
            } while (part >= 0);
        } else {
            if (shots[shot].age == 6) {
                get_angles_to_player(&shots[shot].position, &shots[shot].angle.y);
                angles_to_vector(shots[shot].angle.y, shots[shot].angle.z, 0x300000, &shots[shot].speed);
            }
            shots[shot].position.x += shots[shot].speed.x;
            shots[shot].position.y += shots[shot].speed.y;
            shots[shot].position.z += shots[shot].speed.z;
        }
    }
}

void shot_star(s8 shot)
{
    if (shots[shot].flags > 0) {
        shots[shot].flags |= -0x8000;
        shots[shot].hits |= 128;
        shots[shot].radius = 24;
        shots[shot].model = 146;
        shots[shot].turn_order = 13;
        shots[shot].damage = 128;
        angles_to_vector(shots[shot].angle.y, shots[shot].angle.z, 0x180000, &shots[shot].speed);
    } else {
        if (shots[shot].hit < 0 || shots[shot].position.y > 0 || check_map(&shots[shot].position) || check_far(&shots[shot].position) < 0)
            shots[shot].flags = 0;
        shots[shot].position.x += shots[shot].speed.x;
        shots[shot].position.y += shots[shot].speed.y;
        shots[shot].position.z += shots[shot].speed.z;
        shots[shot].angle.z += 0x1000;
    }
}
