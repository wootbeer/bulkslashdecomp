/* Ground objects */
#include "stage.h"

typedef struct { u16 f0; } Of_strength;
extern Object objects[112];
extern Of_strength strength;
extern Player player;
extern u8 WORK_RAM_LOW[];
extern s32 new_shot(), check_far(), explode_object(), free_object_parts(), get_angles_to_player(), new_shots_fan(), put_on_ground();
extern s32 rotate_matrix(), scatter_object(), slCalcPoint(), slPopMatrix(), slPushUnitMatrix(), slRandom(), turn_angle(), turn_angle_limited();
extern s32 distance(), collide_with_map(), angles_to_vector(), angles_between(), check_map(), slSin(), slMulFX(), distance_to_player(), slDivFX();
extern void slLoadTranslate(), slRotY(), slRotZ(), slTranslate();
extern u32 slSquart();

s32 check_road(place)
    Vector *place;
{
    s8 *types = (s8 *) 0x26C000;
    s8 *p;
    s32 x, z;

    x = (u32)place->x >> 22;
    x &= 0xFF;
    z = ((u32)(-place->z) >> 15) & 0x7F80;
    x -= 64;
    if (x < 0 || x > 128)
        return 0;
    z -= 0x2000;
    if (z < 0 || z > 0x4000)
        return 0;
    x |= z;
    if (*(types + x) | *(types + x + 1) | *(types + x + 128) | *(types + x + 129))
        return 0;
    return 1;
}

s32 check_road_ahead(position, direction)
    Vector *position;
    s32 direction;
{
    s16 values[4][3];
    Vector place;

    values[0][0] = 128;
    values[0][1] = 0;
    values[0][2] = 0;
    values[1][0] = 0;
    values[1][1] = 0;
    values[1][2] = 128;
    values[2][0] = -128;
    values[2][1] = 0;
    values[2][2] = 0;
    values[3][0] = 0;
    values[3][1] = 0;
    values[3][2] = -128;
    place.x = values[direction][0] * 0x10000 + position->x;
    place.z = values[direction][2] * 0x10000 + position->z;
    check_road(&place);
}

void shoot_if_seen(number, kind, position, argument, yaw, pitch)
    s8 number;
    u8 kind;
    Vector *position;
    s16 argument;
    s16 yaw;
    s16 pitch;
{
    if (!(objects[number].hit & 256))
        new_shot(kind, position, argument, yaw, pitch);
}

void obj_gun_turret(s8 number)
{
    s16 angles[2];
    s8 gun;
    Vector muzzle;

    gun = objects[number].after;
    if (objects[number].flags > 0) {
        objects[number].flags |= 0x8160;
        objects[number].hit_by |= 0x8080;
        put_on_ground(number);
        objects[number].shape = 0;
        objects[number].radius = 24;
        objects[number].turn_order = 2;
        objects[number].model = 32;
        objects[number].points = 30;
        objects[number].life = 128;
        objects[number].position.y -= 0x1C0000;
        get_angles_to_player(&objects[number].position, angles);
        objects[number].angle.y = angles[0];
        objects[number].work[0] = 8;
        objects[number].work[1] = 0;
        objects[number].work[4] = 0;
        objects[gun].flags |= 64;
        objects[gun].matrix_flags |= 128;
        objects[gun].turn_order = 7;
        objects[gun].model = 33;
        objects[gun].position.x = 0;
        objects[gun].position.y = 0;
        objects[gun].position.z = 0;
    } else {
        if (check_far(&objects[number].position) < 0)
            free_object_parts(number);
        if (!(objects[number].age & 3)) {
            get_angles_to_player(&objects[number].position, angles);
            objects[number].work[2] = angles[0];
            objects[number].work[3] = angles[1];
        }
        objects[gun].angle.y = turn_angle(objects[gun].angle.y, objects[number].work[2], 1024);
        objects[gun].angle.z = turn_angle_limited(objects[gun].angle.z, objects[number].work[3], 1024, 0x2000);
        if (objects[number].work[4])
            objects[gun].offset.x = -(objects[number].work[4]-- << 18);
        if (!objects[number].work[1])
            if (objects[number].work[0]) {
                if (!(--objects[number].work[0]) && slRandom() < (strength.f0 >> 3) + 0x2000)
                    objects[number].work[1] = 1;
            } else
                objects[number].work[0] = (slRandom() & 7) + 8;
        if (objects[number].work[1] && !(objects[number].age & 3)) {
            if (!(objects[number].hit & 256)) {
                slPushUnitMatrix();
                slLoadTranslate(objects[number].position.x, objects[number].position.y, objects[number].position.z);
                rotate_matrix(7, &objects[gun].angle);
                slCalcPoint(0x280000, -0x140000, 0, &muzzle);
                if (strength.f0 <= 0x7FFF)
                    new_shot(0, &muzzle, 0x8100, objects[gun].angle.y, objects[gun].angle.z);
                else
                    new_shots_fan(0, &muzzle, 0x8100, objects[gun].angle.y, objects[gun].angle.z, 3);
                slPopMatrix();
            }
            objects[number].work[1]--;
            objects[number].work[4] = 8;
        }
        if (!objects[number].life) {
            objects[number].number = 0;
            objects[number].work[14] = 0;
            if (objects[number].hit < 0)
                objects[number].argument = 128;
            else
                objects[number].argument = 0;
            objects[number].after = -1;
            explode_object(number);
            objects[gun].argument = 0x2000;
            scatter_object(gun);
        }
    }
}

void obj_helicopter(s8 number)
{
    ANGLE angles[2];
    Vector place, speed;
    s16 hit;
    s32 dx, dz, y;

    if (objects[number].flags > 0) {
        objects[number].flags |= 0x8360;
        objects[number].hit_by |= 0x8080;
        if (!objects[number].position.y)
            objects[number].position.y = -0x1000000;
        put_on_ground(number);
        objects[number].position.y -= 0x180000;
        objects[number].shape = 0;
        objects[number].radius = 24;
        objects[number].turn_order = 7;
        objects[number].model = 34;
        objects[number].points = 10;
        objects[number].life = 32;
        objects[number].work[0] = 0;
        objects[number].work[1] = 0;
        objects[number].work[2] = 0;
        objects[number].work[3] = 0;
        objects[number].work[4] = 0;
        objects[number].work[5] = 0;
        objects[number].angle.z = -0x1000;
        objects[number].work[28] = 0;
        objects[number].work[29] = objects[number].position.x >> 16;
        objects[number].work[30] = objects[number].position.y >> 16;
        objects[number].work[31] = objects[number].position.z >> 16;
    } else {
        if (check_far(&objects[number].position) < 0)
            free_object_parts(number);
        if (!objects[number].step) {
            angles_to_vector(objects[number].angle.y, 0, 0xC0000, &speed);
            objects[number].speed.x = speed.x;
            objects[number].speed.z = speed.z;
            hit = collide_with_map(&objects[number].position, &objects[number].speed, 32, 16);
            objects[number].position.x += objects[number].speed.x;
            objects[number].position.y += objects[number].speed.y;
            objects[number].position.z += objects[number].speed.z;
            if ((u32)slSquart((objects[number].speed.x >> 16) * (objects[number].speed.x >> 16) + (objects[number].speed.z >> 16) * (objects[number].speed.z >> 16)) <= 3 || (hit & 15) == 15) {
                if (objects[number].speed.y > -0x80000)
                    objects[number].speed.y -= 0x8000;
            } else if (hit < 0)
                if (objects[number].speed.y < 0x80000)
                    objects[number].speed.y += 0x8000;
            if (objects[number].position.y + objects[number].speed.y > objects[number].work[30] * 0x10000) {
                objects[number].position.y = objects[number].work[30] * 0x10000;
                objects[number].speed.y = 0;
            }
            place.x = objects[number].work[29] * 0x10000;
            place.y = objects[number].position.y;
            place.z = objects[number].work[31] * 0x10000;
            if (objects[number].work[1]) {
                if (!(--objects[number].work[1])) {
                    if (!objects[number].work[28])
                        get_angles_to_player(&objects[number].position, angles);
                    else
                        angles_between(&objects[number].position, &place, angles);
                    objects[number].work[3] = angles[0];
                }
            } else
                objects[number].work[1] = (slRandom() & 31) + 32;
            objects[number].angle.y = turn_angle(objects[number].angle.y, objects[number].work[3], 1024);
            if (!objects[number].work[28]) {
                if (distance(&objects[number].position, &place) > 0x3000000)
                    objects[number].work[28] = 1;
            } else if (distance(&objects[number].position, &place) <= 0x3FFFFF)
                objects[number].work[28] = 0;
            if (!(objects[number].argument & 1)) {
                dx = objects[number].position.x - player.position.x;
                if (dx < 0)
                    dx = -dx;
                if (dx <= 0x7FFFFF) {
                    dz = objects[number].position.z - player.position.z;
                    if (dz < 0)
                        dz = -dz;
                    if (dz <= 0x7FFFFF && !objects[number].work[2] && slRandom() <= 0x1FFF)
                        objects[number].work[2] = 6;
                }
            } else {
                dx = objects[number].position.x - player.position.x;
                if (dx < 0)
                    dx = -dx;
                if (dx <= 0x7FFFFF) {
                    dz = objects[number].position.z - player.position.z;
                    if (dz < 0)
                        dz = -dz;
                    if (dz <= 0x7FFFFF && !objects[number].work[2] && slRandom() <= 0x7FFF && !(objects[number].age & 7))
                        objects[number].work[2] = 1;
                }
            }
            if (objects[number].work[2] && !(objects[number].age & 3)) {
                slPushUnitMatrix();
                slLoadTranslate(objects[number].position.x, objects[number].position.y, objects[number].position.z);
                rotate_matrix(objects[number].turn_order, &objects[number].angle);
                slCalcPoint(-0x20000, 0x120000, 0, &place);
                slPopMatrix();
                if (!(objects[number].argument & 1))
                    shoot_if_seen(number, 0, &place, -0x8000, objects[number].angle.y, -0x3000);
                else {
                    new_shot(1, &place, 0x8010, objects[number].angle.y - 0x2000, -0x3000);
                    new_shot(1, &place, 0x8010, objects[number].angle.y, -0x3000);
                    new_shot(1, &place, 0x8010, objects[number].angle.y + 0x2000, -0x3000);
                }
                objects[number].work[2]--;
            }
        } else {
            objects[number].position.y += objects[number].speed.y;
            if (objects[number].speed.y < 0x80000)
                objects[number].speed.y += 0x8000;
            objects[number].angle.y -= 0x1000;
            if (objects[number].work[5] > 0)
                objects[number].work[5] -= 512;
            if (objects[number].position.y > -0x100000) {
                objects[number].position.y = 0;
                objects[number].argument = 8;
                explode_object(number);
            }
            objects[number].position.x += objects[number].speed.x;
            objects[number].position.y += objects[number].speed.y;
            objects[number].position.z += objects[number].speed.z;
        }
        if (!objects[number].life && objects[number].step >= 0) {
            objects[number].number = 0;
            objects[number].step = -1;
            objects[number].speed.x = 0;
            objects[number].speed.y = 0;
            objects[number].speed.z = 0;
        }
        objects[number].frame ^= 1;
    }
}

void obj_diver(s8 object)
{
    s16 values[2];
    s32 dx, dz;
    s16 value;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7CBE;
        objects[object].hit_by |= -32640;
        objects[object].shape = 0;
        objects[object].radius = 24;
        objects[object].turn_order = 13;
        objects[object].model = 37;
        objects[object].points = 1;
        objects[object].life = 16;
        get_angles_to_player(&objects[object].position, values);
        objects[object].angle.y = values[0];
    } else if (check_far(&objects[object].position) < 0 && objects[object].age > 32)
        free_object_parts(object);
    else {
        switch (objects[object].step) {
        case 0:
            dx = objects[object].position.x - player.position.x;
            if (dx < 0)
                dx = -dx;
            if (dx <= 0x1FFFFFF) {
                dz = objects[object].position.z - player.position.z;
                if (dz < 0)
                    dz = -dz;
                if (dz <= 0x1FFFFFF) {
                    objects[object].step++;
                    if (slRandom() <= 0x7FFF) {
                        objects[object].work[1] = 2048;
                        objects[object].work[2] = objects[object].angle.y + 0x2000;
                    } else {
                        objects[object].work[1] = -2048;
                        objects[object].work[2] = objects[object].angle.y - 0x2000;
                    }
                    if (slRandom() < (strength.f0 >> 2) + 0x4000)
                        if (player.form || objects[object].position.y > player.position.y) {
                            objects[object].work[8] = 0;
                            if (strength.f0 <= 0x7FFF)
                                objects[object].work[9] = 1;
                            else
                                objects[object].work[9] = 3;
                        } else {
                            objects[object].work[8] = 1;
                            if (strength.f0 <= 0x7FFF)
                                objects[object].work[9] = 1;
                            else
                                objects[object].work[9] = 2;
                        }
                }
            }
            break;
        case 1:
            objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], 2048);
            objects[object].angle.x += objects[object].work[1];
            break;
        }
        if (objects[object].work[9] && !(objects[object].age & 3)) {
            value = objects[object].work[8];
            if (!value)
                shoot_if_seen(object, 0, &objects[object].position, 0, value, value);
            else
                new_shot(2, &objects[object].position, 4, 0, 0);
            objects[object].work[9]--;
        }
        angles_to_vector(objects[object].angle.y, 0, 0x140000, &objects[object].speed);
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        if (!objects[object].life || check_map(&objects[object].position)) {
            objects[object].argument = 0x1001;
            objects[object].work[0] = objects[object].angle.y;
            objects[object].work[1] = -0x1000;
            objects[object].work[2] = 32;
            explode_object(object);
        }
    }
}

void obj_flying_robot(s8 number)
{
    s16 angles[2];
    Vector muzzle, place;
    s16 frames;

    if (objects[number].flags > 0) {
        objects[number].flags |= 0x8340;
        objects[number].hit_by |= 0x8080;
        objects[number].shape = 0;
        objects[number].radius = 64;
        objects[number].turn_order = 7;
        objects[number].model = 36;
        objects[number].points = 30;
        objects[number].life = 1;
        if (objects[number].argument >= 0)
            objects[number].position.y = -0x1800000 - slMulFX(slRandom(), 0x1000000);
        objects[number].work[1] = 0;
        objects[number].work[4] = 32;
        objects[number].work[8] = objects[number].position.y >> 16;
        objects[number].work[28] = 0;
        objects[number].work[29] = objects[number].position.x >> 16;
        objects[number].work[30] = objects[number].position.y >> 16;
        objects[number].work[31] = objects[number].position.z >> 16;
        get_angles_to_player(&objects[number].position, angles);
        objects[number].angle.y = angles[0];
    } else {
        if (check_far(&objects[number].position) < 0)
            free_object_parts(number);
        switch (objects[number].step) {
        case 0:
            if (objects[number].work[4] <= 31)
                objects[number].work[4]++;
            if (objects[number].work[1]) {
                if (!(--objects[number].work[1]))
                    objects[number].step++;
            } else
                objects[number].work[1] = (slRandom() & 15) + 16;
            objects[number].angle.z = turn_angle(objects[number].angle.z, 0, 512);
            place.x = objects[number].work[29] * 0x10000;
            place.y = objects[number].position.y;
            place.z = objects[number].work[31] * 0x10000;
            if (!objects[number].work[28]) {
                if (distance(&objects[number].position, &place) > 0x3000000)
                    objects[number].work[28] = 1;
            } else if (distance(&objects[number].position, &place) <= 0x3FFFFF)
                objects[number].work[28] = 0;
            break;
        case 1:
            frames = objects[number].work[4] - 2;
            objects[number].work[4] = frames;
            if (objects[number].work[4] <= 0) {
                objects[number].step++;
                objects[number].work[1] = 32;
                objects[number].work[4] = 0;
                place.x = objects[number].work[29] * 0x10000;
                place.y = objects[number].position.y;
                place.z = objects[number].work[31] * 0x10000;
                slPushUnitMatrix();
                slLoadTranslate(objects[number].position.x, objects[number].position.y, objects[number].position.z);
                rotate_matrix(objects[number].turn_order, &objects[number].angle);
                slCalcPoint(0x780000, -0xC0000, -0x180000, &muzzle);
                slPopMatrix();
                if (!objects[number].work[28])
                    get_angles_to_player(&muzzle, &objects[number].work[2]);
                else
                    angles_between(&muzzle, &place, &objects[number].work[2]);
            }
            break;
        case 2:
            if (!(--objects[number].work[1])) {
                objects[number].step++;
                objects[number].work[6] = 3;
            }
            objects[number].angle.y = turn_angle(objects[number].angle.y, objects[number].work[2], 0x1000);
            objects[number].angle.z = turn_angle_limited(objects[number].angle.z, objects[number].work[3], 2048, 0x3000);
            break;
        default:
            if (objects[number].work[1] < 0)
                objects[number].work[1] += 2;
            if (objects[number].work[6] && !(objects[number].age & 1)) {
                slPushUnitMatrix();
                slLoadTranslate(objects[number].position.x, objects[number].position.y, objects[number].position.z);
                rotate_matrix(objects[number].turn_order, &objects[number].angle);
                slCalcPoint(0x780000, -0xC0000, -0x180000, &place);
                slPopMatrix();
                shoot_if_seen(number, 3, &place, -0x7FE8, objects[number].angle.y, objects[number].angle.z);
                objects[number].work[6]--;
                if (!objects[number].work[6]) {
                    objects[number].step = 0;
                    objects[number].work[1] = 0;
                    objects[number].work[4] = 12;
                } else
                    objects[number].work[1] = -16;
            }
            break;
        }
        objects[number].position.y = objects[number].work[8] * 0x10000 + slMulFX(slSin(objects[number].work[9]), 0x100000);
        objects[number].work[9] += 1024;
        if (objects[number].unknown_7A)
            objects[number].unknown_7A--;
        angles_to_vector(objects[number].angle.y, 0, objects[number].work[4] * 0x10000, &objects[number].speed);
        objects[number].position.x += objects[number].speed.x;
        objects[number].position.y += objects[number].speed.y;
        objects[number].position.z += objects[number].speed.z;
        if (!objects[number].life || check_map(&objects[number].position) || objects[number].position.y >= 0) {
            objects[number].number = 0;
            objects[number].argument = 9;
            objects[number].work[0] = objects[number].angle.y;
            objects[number].work[1] = -0x2000;
            objects[number].work[2] = 24;
            explode_object(number);
        }
    }
}

void obj_antiair_gun(s8 number)
{
    s16 angles[2];
    s8 part;
    s32 quotient;
    Vector place;

    if (objects[number].flags > 0) {
        objects[number].flags |= 0x8140;
        objects[number].hit_by |= 0x8080;
        put_on_ground(number);
        objects[number].position.y -= 0x170000;
        objects[number].shape = 0;
        objects[number].radius = 32;
        objects[number].turn_order = 2;
        objects[number].model = 40;
        objects[number].points = 30;
        objects[number].life = 128;
        part = objects[number].after;
        objects[part].shape = 0;
        objects[part].radius = 64;
        objects[part].turn_order = 3;
        objects[part].model = 42;
        objects[part].angle.z = 0x3000;
        objects[part].position.x = 0;
        objects[part].position.y = -0x100000;
        objects[part].position.z = 0x180000;
        part = objects[part].after;
        objects[part].shape = 0;
        objects[part].radius = 64;
        objects[part].turn_order = 3;
        objects[part].model = 41;
        get_angles_to_player(&objects[number].position, angles);
        objects[number].angle.y = angles[0];
        objects[part].angle.z = 0x3000;
        objects[part].position.x = 0;
        objects[part].position.y = -0x100000;
        objects[part].position.z = -0x180000;
        objects[number].work[1] = 0;
        objects[number].work[2] = 0;
        objects[number].work[4] = 0;
        objects[number].work[5] = 0;
    } else {
        if (check_far(&objects[number].position) < 0)
            free_object_parts(number);
        part = objects[number].after;
        quotient = slDivFX(WORK_RAM_LOW, distance_to_player(&objects[number].position));
        slPushUnitMatrix();
        slTranslate(player.position.x, player.position.y, player.position.z);
        slRotY((s16)(player.yaw - 0x4000));
        slRotZ((s16)(-player.pitch));
        slCalcPoint(slMulFX(player.throttle, quotient), 0, 0, &place);
        slPopMatrix();
        angles_between(&objects[number].position, &place, angles);
        objects[number].angle.y = turn_angle(objects[number].angle.y, angles[0], 1024);
        objects[part].angle.z = turn_angle(objects[part].angle.z, angles[1], 1024);
        if (objects[part].angle.z <= 4095)
            objects[part].angle.z = 0x1000;
        objects[objects[part].after].angle.z = objects[part].angle.z;
        if (objects[number].position.y - 0x400000 > player.position.y && !objects[number].work[1])
            if (objects[number].work[2]) {
                if (!(--objects[number].work[2]) && slRandom() < (strength.f0 >> 3) + 0x2000)
                    objects[number].work[1] = 6;
            } else
                objects[number].work[2] = (slRandom() & 7) + 8;
        if (objects[number].work[1] && !(objects[number].age & 1)) {
            slPushUnitMatrix();
            slLoadTranslate(objects[number].position.x, objects[number].position.y, objects[number].position.z);
            slRotY((s16)(-objects[number].angle.y));
            slRotZ((s16)(-objects[part].angle.z));
            if (objects[number].work[1] & 1) {
                slCalcPoint(0x6C0000, -0x100000, -0x180000, &place);
                shoot_if_seen(number, 0, &place, -0x7FE0, objects[number].angle.y, objects[part].angle.z);
                objects[number].work[4] = 32;
            } else {
                slCalcPoint(0x6C0000, -0x100000, 0x180000, &place);
                shoot_if_seen(number, 0, &place, -0x7FE0, objects[number].angle.y, objects[part].angle.z);
                objects[number].work[5] = 32;
            }
            slPopMatrix();
            objects[number].work[1]--;
        }
        if (!objects[number].life) {
            objects[number].number = 0;
            objects[number].hit_by &= 0x7F7F;
            objects[number].work[14] = 0;
            if (objects[number].hit < 0)
                objects[number].argument = 128;
            else
                objects[number].argument = 0;
            part = objects[number].after;
            objects[part].argument = 0x2000;
            part = objects[part].after;
            objects[part].argument = 0x2000;
            scatter_object(number);
            explode_object(number);
        } else {
            part = number;
            number = objects[part].after;
            if (objects[part].work[4] > 0) {
                objects[number].offset.x = -objects[part].work[4] * 0x10000;
                objects[part].work[4] -= 4;
            }
            number = objects[number].after;
            if (objects[part].work[5] > 0) {
                objects[number].offset.x = -objects[part].work[5] * 0x10000;
                objects[part].work[5] -= 4;
            }
        }
    }
}
