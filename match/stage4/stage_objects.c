/* Stage objects */
#include "stage.h"

extern Player player;
extern Object objects[112];
extern u16 strength;
extern Target targets[16];
extern s8 object_destroyed[], bomb_objects[];
extern u8 bomb_shield_blank[], bomb_shield_text[];
extern s16 message_wanted, targets_left;
extern s32 distance_to_player(), slCalcPoint(), slDivFX(), slMulFX(), slPopMatrix(), slPushUnitMatrix(), slRandom(), check_map();
extern s32 explode_object(), free_object_parts(), angles_between(), check_far(), new_object(), new_shot(), rotate_matrix(), turn_angle();
extern s32 get_angles_to_player(), put_on_ground(), slGetTranslate(), slTranslate(), slSin(), abs(), clear_gauge(), free_later_parts();
extern s32 music_fade_to(), say_line(), text_locate(), slow_down(), distance(), draw_gauge();
extern void slLoadTranslate(), slRotY(), slRotZ(), slUnitTranslate(), slPrint(), slRotX();

void get_player_position(not_used, x_y_z)
    s32 not_used;
    Vector *x_y_z;
{
    x_y_z->x = player.position.x;
    x_y_z->y = player.position.y;
    x_y_z->z = player.position.z;
}

s32 aim_ahead_of_player(Vector *position2, s16 speed, s32 x_y_z)
{
    Point unused;
    s32 quotient;

    quotient = slDivFX(speed * 0x10000, distance_to_player(position2));
    if (quotient >= 0) {
        slPushUnitMatrix();
        slLoadTranslate(player.position.x, player.position.y, player.position.z);
        slRotY((s16)(player.yaw - 0x4000));
        slRotZ((s16)(-player.pitch));
        slCalcPoint(slMulFX(player.throttle, quotient), 0, 0, x_y_z);
        slPopMatrix();
    }
    return quotient;
}

void add_to_vector(x_y_z, x_y_z2)
    Vector *x_y_z;
    Vector *x_y_z2;
{
    x_y_z->x += x_y_z2->x;
    x_y_z->y += x_y_z2->y;
    x_y_z->z += x_y_z2->z;
}

void subtract_from_vector(x_y_z, x_y_z2)
    Vector *x_y_z;
    Vector *x_y_z2;
{
    x_y_z->x -= x_y_z2->x;
    x_y_z->y -= x_y_z2->y;
    x_y_z->z -= x_y_z2->z;
}

void scatter_in_space(object)
    s8 object;
{
    s16 orders[8] = {4, 5, 6, 7, 9, 8, 4, 9};
    s8 next;
    s32 value;

    do {
        objects[object].flags &= ~0x4364;
        objects[object].flags |= 0x8002;
        objects[object].matrix_flags &= 0x7F7E;
        objects[object].hit_by &= 0x7F7F;
        objects[object].kind = 62;
        objects[object].position.x = objects[object].matrix.place.x;
        objects[object].position.y = objects[object].matrix.place.y;
        objects[object].position.z = objects[object].matrix.place.z;
        objects[object].angle.x = 0;
        objects[object].angle.y = 0;
        objects[object].angle.z = 0;
        objects[object].parts = 1;
        objects[object].root = object;
        objects[object].before = -1;
        next = objects[object].after;
        objects[object].after = -1;
        objects[object].index = 0;
        objects[object].parent = -1;
        objects[object].speed.x = slMulFX(slRandom(), 0xC0000) - 0x60000;
        objects[object].speed.y = slMulFX(slRandom(), 0xC0000) - 0x60000;
        objects[object].speed.z = slMulFX(slRandom(), 0xC0000) - 0x60000;
        value = slRandom();
        value &= 7;
        objects[object].angle.x = (value & 1) ? (3072) : (-3072);
        objects[object].angle.y = (value & 2) ? (3072) : (-3072);
        objects[object].angle.z = (value & 4) ? (3072) : (-3072);
        objects[object].turn_order = orders[slRandom() & 7];
        objects[object].age = (slRandom() & 15) - 32;
        object = next;
    } while (object >= 0);
}

void obj_space_debris(u8 object)
{
    objects[object].position.x += objects[object].speed.x;
    objects[object].position.y += objects[object].speed.y;
    objects[object].position.z += objects[object].speed.z;
    if (!objects[object].age || check_map(&objects[object].position))
        explode_object(object);
}

void obj_gone(s8 object)
{
    free_object_parts(object);
}

void obj_spiny_turret(s8 object)
{
    Vector place;
    Angles angles;

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8140;
        objects[object].hit_by |= 0x8080;
        objects[object].shape = 0;
        objects[object].radius = 48;
        objects[object].turn_order = 7;
        objects[object].model = 57;
        objects[object].points = 100;
        objects[object].life = 96;
        objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = 0x20000));
        objects[object].work[16] = 0;
    }
    if (!((objects[object].age + object) & 3)) {
        if (aim_ahead_of_player(&objects[object].position, 24, &place) <= 0) {
            place.x = player.position.x;
            place.y = player.position.y;
            place.z = player.position.z;
        }
        angles_between(&objects[object].position, &place, &angles);
        objects[object].work[2] = angles.x;
        objects[object].work[3] = angles.y;
    }
    if (!objects[object].age) {
        objects[object].angle.y = objects[object].work[2];
        objects[object].angle.z = objects[object].work[3];
        objects[object].age = slRandom() & 255;
    } else {
        objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], 1024);
        objects[object].angle.z = turn_angle(objects[object].angle.z, objects[object].work[3], 1024);
        if (!(objects[object].age & 31))
            objects[object].work[16] = (strength >> 12) + 1;
    }
    if (objects[object].work[16]) {
        objects[object].work[16]--;
        if (!(objects[object].hit & 256) && !(objects[object].work[16] & 3)) {
            slPushUnitMatrix();
            slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
            rotate_matrix(7, &objects[object].angle);
            slCalcPoint(0x280000, 0, 0, &place);
            angles.y = objects[object].angle.y + ((u32)((slRandom() - 0x8000) * (strength >> 3)) >> 16);
            angles.z = objects[object].angle.z + ((u32)((slRandom() - 0x8000) * (strength >> 3)) >> 16);
            new_shot(5, &place, 0x8018, angles.y, angles.z);
            slPopMatrix();
        }
    }
    if (!objects[object].life) {
        objects[object].number = 0;
        new_object(24, &objects[object].position, 2, 0);
        objects[object].argument = 0;
        explode_object(object);
    }
    if (check_far(&objects[object].position) < 0)
        free_object_parts(object);
}

void obj_twin_gun(s8 object)
{
    s32 side = 0;
    s16 angles[2];
    s8 gun;
    s16 pitch, wanted;
    Vector place;

    gun = objects[object].after;
    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8160;
        objects[object].hit_by |= 0x8080;
        put_on_ground(object);
        objects[object].shape = 0;
        objects[object].radius = 48;
        objects[object].turn_order = 2;
        objects[object].model = 63;
        objects[object].points = 50;
        objects[object].life = 96;
        objects[object].position.y -= 0x120000;
        objects[object].work[0] = 8;
        objects[object].work[1] = 0;
        objects[gun].flags |= 64;
        objects[gun].matrix_flags = objects[gun].matrix_flags;
        objects[gun].turn_order = 3;
        objects[gun].model = 64;
        objects[gun].position.x = side;
        objects[gun].position.y = -0x100000;
        objects[gun].position.z = side;
        objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = 0x20000));
        objects[gun].scale.x = (objects[gun].scale.y = (objects[gun].scale.z = 0x20000));
    } else {
        if (!objects[object].work[1]) {
            if (!(objects[object].age & 3)) {
                get_angles_to_player(&objects[object].position, angles);
                objects[object].work[2] = angles[0];
                objects[object].work[3] = angles[1];
            }
            angles[0] = turn_angle(objects[object].angle.y, objects[object].work[2], 512);
            if (angles[0] != objects[object].angle.y)
                objects[object].angle.y = angles[0];
            pitch = objects[gun].angle.z;
            wanted = objects[object].work[3];
            if (pitch != wanted)
                if (pitch > wanted) {
                    if (pitch > -0x2000) {
                        objects[gun].angle.z -= 512;
                        if (objects[gun].angle.z < objects[object].work[3])
                            objects[gun].angle.z = objects[object].work[3];
                    }
                } else if (objects[gun].angle.z <= 0x37FF) {
                    objects[gun].angle.z += 512;
                    if (objects[gun].angle.z > objects[object].work[3])
                        objects[gun].angle.z = objects[object].work[3];
                }
            if (!(objects[object].hit & 256) && !(objects[object].age & 7) && slRandom() <= 0x1998) {
                slPushUnitMatrix();
                rotate_matrix(2, &objects[object].angle);
                rotate_matrix(3, &objects[gun].angle);
                slTranslate(0x600000, -0x100000, 0x200000);
                slGetTranslate(&place);
                place.x += objects[object].position.x;
                place.y += objects[object].position.y;
                place.z += objects[object].position.z;
                new_shot(0, &place, 0x8110, objects[object].angle.y, objects[gun].angle.z);
                slUnitTranslate(0);
                slTranslate(0x600000, -0x100000, -0x200000);
                slGetTranslate(&place);
                place.x += objects[object].position.x;
                place.y += objects[object].position.y;
                place.z += objects[object].position.z;
                new_shot(0, &place, 0x8110, objects[object].angle.y, objects[gun].angle.z);
                slPopMatrix();
                objects[object].work[0] = 8;
                objects[object].work[1] = 8;
            }
        } else {
            extern void slTranslate();
            extern void slGetTranslate();
            slPushUnitMatrix();
            rotate_matrix(3, &objects[gun].angle);
            slTranslate(-(objects[object].work[1]-- << 16), -0x100000, 0);
            slGetTranslate(&place);
            objects[gun].position.x = place.x;
            objects[gun].position.y = place.y;
            objects[gun].position.z = place.z;
            slPopMatrix();
        }
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        if (!objects[object].life) {
            objects[object].number = 0;
            objects[object].argument = 128;
            scatter_in_space(object);
        }
    }
}

void obj_gone_2(s8 object)
{
    free_object_parts(object);
}

void obj_mines(s8 object)
{
    s16 part, count;
    s32 value;

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8000;
        part = object;
        do {
            objects[part].matrix_flags |= 0x8080;
            objects[part].hit_by |= 0x8880;
            objects[part].position.y = player.position.y;
            objects[part].position.x += (slRandom() & 511) - 256 << 16;
            objects[part].position.y += (slRandom() & 511) - 256 << 16;
            objects[part].position.z += (slRandom() & 511) - 256 << 16;
            objects[part].shape = 0;
            objects[part].radius = 20;
            objects[part].turn_order = 7;
            objects[part].model = 67;
            objects[part].points = 2;
            objects[part].life = 8;
            objects[part].angle.y = slRandom();
            objects[part].work[0] = (u32)objects[part].position.y >> 16;
            objects[part].work[1] = slRandom();
            objects[part].position.y = (objects[part].work[0] << 16) + slMulFX(slSin(objects[part].work[1]), 0x100000);
            value = slRandom();
            objects[part].work[2] = (value & 511) - 256;
            if (objects[part].work[2] > 0)
                objects[part].work[2] = value & 511;
            else
                objects[part].work[2] -= 256;
            objects[part].step = 0;
            objects[part].unknown_7A = 0;
            part = objects[part].after;
        } while (part >= 0);
        objects[object].work[30] = 0;
        objects[object].work[31] = 0;
    } else {
        if (check_far(&objects[object].position) < 0) {
            free_object_parts(object);
            return;
        }
        if (objects[object].work[30]) {
            if (!(objects[object].work[31] & 1)) {
                count = 0;
                part = object;
                while (part >= 0) {
                    if (!objects[part].unknown_7A)
                        count++;
                    if (!objects[part].step) {
                        objects[part].step++;
                        break;
                    }
                    part = objects[part].after;
                }
                if (!count) {
                    free_object_parts(object);
                    return;
                }
            }
            objects[object].work[31]++;
        }
        part = object;
        while (part >= 0) {
            switch (objects[part].step) {
            case 0:
                objects[part].angle.z += 128;
                objects[part].position.y = (objects[part].work[0] << 16) + slMulFX(slSin(objects[part].work[1]), 0x100000);
                objects[part].work[1] += 512;
                objects[part].angle.y += objects[part].work[2];
                if (check_map(&objects[part].position)) {
                    objects[part].step++;
                    objects[part].unknown_7A = 1;
                    objects[part].life = 0;
                    objects[part].hidden = 1;
                } else if (objects[part].hit & 0x8080) {
                    objects[part].step++;
                    objects[object].work[30] = 1;
                }
                break;
            case 1:
                if (!objects[part].unknown_7A) {
                    objects[part].unknown_7A++;
                    objects[part].life = 0;
                    objects[part].hidden = 1;
                    new_shot(4, &objects[part].position, 0, 0, 0);
                }
                break;
            }
            part = objects[part].after;
        }
    }
}

void choose_bomb_targets(void)
{
    s32 i;

    if (object_destroyed[255]) {
        for (i = 0; i <= 3; i++)
            targets[i].on = 1;
        for (i = 4; i <= 7; i++)
            targets[i].on = 3;
    } else {
        for (i = 0; i <= 3; i++)
            targets[i].on = 3;
        for (i = 4; i <= 7; i++)
            targets[i].on = 2;
    }
}

void obj_bomb_place(s8 object)
{
    s8 marker, bomb;
    s32 i;
    Gauge gauge;

    marker = objects[object].after;
    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8140;
        objects[object].shape = 0;
        objects[object].radius = 512;
        objects[object].turn_order = 0;
        objects[object].model = 82;
        if (object_destroyed[objects[object].argument & 255]) {
            objects[object].flags &= ~256;
            objects[object].step = 1;
            objects[object].frame++;
            free_later_parts(object, 1);
        } else {
            objects[marker].flags |= 128;
            objects[marker].model = 656;
            objects[marker].color = 0x3980;
            objects[marker].position.x = 0;
            objects[marker].position.y = -0x800000;
            objects[marker].position.z = 0;
            objects[marker].sprite_scale = 0x40000;
        }
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        switch (objects[object].step) {
        case 0:
            objects[marker].position.y = slMulFX(slSin(objects[object].work[0]), 0x40000) - 0xE00000;
            objects[object].work[0] += 2048;
            for (i = 0; i <= 3; i++) {
                bomb = bomb_objects[i];
                if (bomb >= 0 && abs(objects[object].position.x - objects[bomb].position.x) < 0x600000 && abs(objects[object].position.y - objects[bomb].position.y) < 0x600000 && abs(objects[object].position.z - objects[bomb].position.z) < 0x600000 && !objects[bomb].step) {
                    objects[object].flags &= ~256;
                    object_destroyed[objects[object].argument] = 1;
                    objects[object].step = 1;
                    objects[object].frame++;
                    free_later_parts(object, 1);
                    objects[object].work[1] = 32;
                    object_destroyed[objects[bomb].argument + 4] = 1;
                    object_destroyed[objects[bomb].argument + 8] = -1;
                    objects[bomb].number = 0;
                    free_object_parts(bomb);
                    object_destroyed[255] = 0;
                    choose_bomb_targets();
                    say_line(2, 0);
                    slPrint(bomb_shield_blank, text_locate(11, 1));
                    gauge.column = 10;
                    gauge.row = 2;
                    gauge.length = 10;
                    clear_gauge(gauge);
                    targets_left--;
                    if (targets_left == 1)
                        music_fade_to(2, 32);
                    if (!targets_left)
                        new_object(4, &objects[object].position, 0, 1);
                    else
                        message_wanted = 2;
                    break;
                }
            }
            break;
        case 1:
            if (objects[object].work[1]) {
                objects[object].work[1]--;
                objects[object].hit |= 1;
            }
            break;
        }
    }
}

void obj_bomb(s8 object)
{
    Vector unused;
    s32 part;
    Vector place;
    Gauge gauge;

    part = objects[object].after;
    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8040;
        objects[object].hit_by |= 128;
        objects[object].shape = 0;
        objects[object].radius = 24;
        objects[object].turn_order = 2;
        objects[object].model = 81;
        objects[object].life = 512;
        objects[object].damage = 0;
        objects[object].work[0] = 0;
        objects[object].work[1] = 0;
        objects[object].work[28] = objects[object].life;
        objects[object].work[29] = objects[object].position.x >> 16;
        objects[object].work[30] = objects[object].position.y >> 16;
        objects[object].work[31] = objects[object].position.z >> 16;
        bomb_objects[objects[object].argument] = object;
        objects[part].flags |= 64;
        objects[part].hit_by |= 0x4000;
        objects[part].position.x = (objects[part].position.y = (objects[part].position.z = 0));
        objects[part].shape = 0;
        objects[part].radius = 64;
        objects[part].turn_order = 4;
        objects[part].model = 80;
        objects[part].scale.x = (objects[part].scale.y = (objects[part].scale.z = 0x18000));
        objects[part].life = -1;
        part = objects[part].after;
        objects[part].flags |= 128;
        objects[part].shape = 0;
        objects[part].radius = 512;
        objects[part].model = 658;
        objects[part].color = 0x3990;
        objects[part].position.x = 0;
        objects[part].position.y = -0x380000;
        objects[part].position.z = 0;
        objects[part].sprite_scale = 0x20000;
        targets[objects[object].argument + 4].number = objects[object].argument + 4;
        targets[objects[object].argument + 4].map_x = 570;
        targets[objects[object].argument + 4].map_y = 272;
        targets[objects[object].argument + 4].x = objects[object].position.x;
        targets[objects[object].argument + 4].z = objects[object].position.z;
        choose_bomb_targets();
    } else {
        switch (objects[object].step) {
        case 0:
            if ((s8)objects[object].hit < 0 && player.form && !player.transforming && ((object_destroyed[255] && objects[object].work[1]) || !object_destroyed[255])) {
                if (!objects[object].work[1]) {
                    objects[object].hit_by |= 0x4000;
                    slPrint(bomb_shield_text, text_locate(11, 1));
                }
                slPushUnitMatrix();
                slLoadTranslate(player.old_position.x, player.old_position.y, player.old_position.z);
                slRotY(player.yaw);
                slRotX((s16)(player.pitch + player.tilt));
                slCalcPoint(0, 0, player.radius + objects[object].radius << 16, &place);
                slPopMatrix();
                if (distance(&objects[object].position, &place) <= 0xFFFFF) {
                    objects[object].speed.x = place.x - objects[object].position.x;
                    objects[object].speed.y = place.y - objects[object].position.y;
                    objects[object].speed.z = place.z - objects[object].position.z;
                } else {
                    objects[object].speed.x = place.x - objects[object].position.x >> 1;
                    objects[object].speed.y = place.y - objects[object].position.y >> 1;
                    objects[object].speed.z = place.z - objects[object].position.z >> 1;
                }
                if (objects[part].scale.x > 0) {
                    objects[part].scale.x -= 0x4000;
                    if (objects[part].scale.x < 0)
                        objects[part].scale.x = 0;
                    objects[part].scale.y = (objects[part].scale.z = objects[part].scale.x);
                    objects[part].radius = slMulFX(objects[part].scale.x, 0x300000) >> 16;
                }
                objects[object].flags &= ~512;
                objects[object].work[1] = 1;
                object_destroyed[255] = 1;
                choose_bomb_targets();
                gauge.column = 10;
                gauge.row = 2;
                gauge.length = 10;
                gauge.color = 2;
                gauge.amount = slDivFX(objects[object].work[28] << 16, objects[object].life << 16);
                draw_gauge(gauge);
            } else {
                if (objects[object].work[1]) {
                    objects[object].hit_by &= 0x3FFF;
                    slPushUnitMatrix();
                    slRotY(player.yaw);
                    slRotX((s16)(player.pitch + player.tilt));
                    slCalcPoint(0, 0, 0x100000, &objects[object].speed);
                    slPopMatrix();
                    slPrint(bomb_shield_blank, text_locate(11, 1));
                    gauge.column = 10;
                    gauge.row = 2;
                    gauge.length = 10;
                    clear_gauge(gauge);
                }
                slow_down(object, 0x8000);
                if (objects[part].scale.x < 0x18000) {
                    objects[part].scale.x += 0x2000;
                    if (objects[part].scale.x > 0x18000)
                        objects[part].scale.x = 0x18000;
                    objects[part].scale.y = (objects[part].scale.z = objects[part].scale.x);
                    objects[part].radius = slMulFX(objects[part].scale.x, 0x300000) >> 16;
                }
                objects[object].flags |= 512;
                if (objects[object].work[1]) {
                    object_destroyed[255] = 0;
                    choose_bomb_targets();
                }
                objects[object].work[1] = 0;
            }
            place.x = objects[object].position.x + objects[object].speed.x;
            place.y = objects[object].position.y + objects[object].speed.y;
            place.z = objects[object].position.z + objects[object].speed.z;
            if (place.y > -0x200000) {
                objects[object].position.y = -0x200000;
                objects[object].speed.y = 0;
            }
            if (place.y < -0x8E00000) {
                objects[object].position.y = -0x8E00000;
                objects[object].speed.y = 0;
            }
            if (check_map(&place)) {
                objects[object].speed.x = -objects[object].speed.x;
                objects[object].speed.y = -objects[object].speed.y;
                objects[object].speed.z = -objects[object].speed.z;
            }
            objects[object].position.x += objects[object].speed.x;
            objects[object].position.y += objects[object].speed.y;
            objects[object].position.z += objects[object].speed.z;
            targets[objects[object].argument + 4].x = objects[object].position.x;
            targets[objects[object].argument + 4].z = objects[object].position.z;
            objects[object].angle.y += 256;
            objects[part].angle.x += 512;
            objects[part].angle.y -= 512;
            part = objects[part].after;
            if (objects[object].work[1])
                objects[part].hidden = -1;
            else
                objects[part].hidden = 0;
            objects[part].position.y = slMulFX(slSin(objects[object].work[0]), 0x40000) - 0x380000;
            objects[object].work[0] += 2048;
            if (!objects[object].life) {
                new_object(15, &objects[object].position, 0, 1);
                if (objects[object].work[1]) {
                    slPrint(bomb_shield_blank, text_locate(11, 1));
                    gauge.column = 10;
                    gauge.row = 2;
                    gauge.length = 10;
                    clear_gauge(gauge);
                    object_destroyed[255] = 0;
                    choose_bomb_targets();
                }
                objects[object].hit_by |= 0x4080;
                objects[object].step = 1;
                objects[object].work[0] = 8;
                objects[object].hidden = -1;
            }
            break;
        case 1:
            part = new_object(15, &place, 2, 1);
            if (part >= 0)
                objects[part].work[3] = (objects[part].work[4] = (objects[part].work[5] = 64));
            if (!(objects[object].age & 1)) {
                place.x = objects[object].position.x + slMulFX(0x800000, slRandom()) - 0x400000;
                place.y = objects[object].position.y + slMulFX(0x800000, slRandom()) - 0x400000;
                place.z = objects[object].position.z + slMulFX(0x800000, slRandom()) - 0x400000;
                new_shot(4, &place, 4, 0, 0);
                if (!(--objects[object].work[0])) {
                    objects[object].step = -1;
                    say_line(13, 0);
                }
            }
            objects[object].position.x += objects[object].speed.x;
            objects[object].position.y += objects[object].speed.y;
            objects[object].position.z += objects[object].speed.z;
            break;
        }
        if (check_far(&objects[object].position) < 0 || objects[object].step < 0) {
            objects[object].position.x = objects[object].work[29] << 16;
            objects[object].position.y = objects[object].work[30] << 16;
            objects[object].position.z = objects[object].work[31] << 16;
            targets[objects[object].argument + 4].x = objects[object].position.x;
            targets[objects[object].argument + 4].z = objects[object].position.z;
            objects[object].speed.x = (objects[object].speed.y = (objects[object].speed.z = 0));
            if (check_far(&objects[object].position) < 0) {
                bomb_objects[objects[object].argument] = -1;
                free_object_parts(object);
            }
            objects[object].hidden = 0;
            objects[object].life = objects[object].work[28];
            objects[object].step = 0;
            objects[object].hit_by &= 0x3FFF;
            objects[object].work[1] = 0;
        }
    }
}
