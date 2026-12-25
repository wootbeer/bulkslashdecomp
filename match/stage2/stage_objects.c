/* Stage objects */
#include "stage.h"

extern s32 abs(), angles_to_vector(), check_far(), collide_with_map(), free_object_parts(), get_angles_to_player(), new_flyby(), new_shots_fan(), put_on_ground(), scatter_object();
extern s32 check_far(), explode_object(), free_later_parts(), free_object_parts(), music_fade_to(), new_object(), put_on_ground(), say_line(), slMulFX(), slRandom(), slSin();
extern s32 check_far(), free_object_parts(), new_object(), slCos(), slSin();
extern s32 angles_to_vector(), check_far_shot(), check_map();
extern Object objects[112];
extern Player player;
extern s16 message_wanted, targets_left;
extern s8 object_destroyed[], target_shield_down[];
extern Shot shots[64];
extern s32 check_far(), free_object_parts(), get_angles_to_player(), new_shot(), put_on_ground(), scatter_object(), slPopMatrix();
extern s32 slPushUnitMatrix(), slRandom(), slTranslate(), turn_angle(), turn_angle_limited(), check_map(), explode_object(), slMulFX(), slSin();
extern s32 angles_to_vector(), new_object();
extern void slGetTranslate(), slLoadTranslate(), slRotY(), slRotZ();
extern u32 slSquart();

void obj_dome_turret(s8 object2)
{
    s16 values[2];
    u8 values2[12];
    s8 object;
    s16 value;

    object = objects[object2].after;
    if (objects[object2].flags > 0) {
        objects[object2].flags |= -0x7EA0;
        objects[object2].hit_by |= -32640;
        put_on_ground(object2);
        get_angles_to_player(&objects[object2].position, values);
        objects[object2].shape = 0;
        objects[object2].radius = 64;
        objects[object2].turn_order = 2;
        objects[object2].model = 48;
        objects[object2].points = 30;
        objects[object2].life = 128;
        objects[object2].position.y -= 0x190000;
        objects[object2].angle.y = values[0];
        objects[object2].work[0] = 8;
        objects[object2].work[1] = 0;
        objects[object].flags |= 64;
        objects[object].position.x = 0x1B0000;
        objects[object].position.y = 0;
        objects[object].position.z = 0;
        objects[object2].angle.z = values[1];
        objects[object].turn_order = 3;
        objects[object].model = 49;
    } else {
        if (check_far(&objects[object2].position) < 0)
            free_object_parts(object2);
        if (!(objects[object2].age & 3)) {
            get_angles_to_player(&objects[object2].position, values);
            objects[object2].work[2] = values[0];
            objects[object2].work[3] = values[1];
        }
        objects[object2].angle.y = turn_angle(objects[object2].angle.y, objects[object2].work[2], 512);
        objects[object].angle.z = turn_angle_limited(objects[object].angle.z, objects[object2].work[3], 512, 0x2000);
        value = objects[object2].work[1];
        if (value) {
            objects[object].position.x = 0x1B0000 - value * 0x20000;
            objects[object2].work[1]--;
        }
        if (objects[object2].work[0]) {
            if (!(--objects[object2].work[0]) && slRandom() <= 0x7FFF)
                objects[object2].work[4] = 1;
        } else
            objects[object2].work[0] = (slRandom() & 15) + 16;
        if (objects[object2].work[4] && !(objects[object2].age & 3)) {
            if (!(objects[object2].hit & 256)) {
                slPushUnitMatrix();
                slLoadTranslate(objects[object2].position.x, objects[object2].position.y, objects[object2].position.z);
                slRotY((s16)(-objects[object2].angle.y));
                slTranslate(0x1B0000, 0, 0);
                slRotZ((s16)(-objects[object].angle.z));
                slTranslate(0x260000, 0, 0);
                slGetTranslate(values2);
                slPopMatrix();
                new_shot(16, values2, 32, objects[object2].angle.y, objects[object].angle.z);
                objects[object2].work[1] = 8;
            }
            objects[object2].work[4]--;
        }
        if (!objects[object2].life) {
            objects[object2].number = 0;
            objects[object2].argument = 0;
            objects[object].argument = 0;
            scatter_object(object2);
        }
    }
}

void free_drone_laser(s8 object)
{
    if (objects[object].work[16] >= 0)
        free_object_parts((s8)objects[object].work[16]);
}

void obj_drone(s8 object)
{
    Vector unused;
    s16 angles[2];
    s8 part;
    s32 hit;
    Vector speed;

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8360;
        objects[object].hit_by |= 0x8080;
        objects[object].position.y = 0;
        put_on_ground(object);
        if (!objects[object].position.y)
            objects[object].position.y = -0x1000000;
        else
            objects[object].position.y -= 0x200000;
        objects[object].shape = 0;
        objects[object].radius = 24;
        objects[object].turn_order = 6;
        objects[object].model = 53;
        objects[object].points = 10;
        objects[object].life = 48;
        objects[object].work[0] = 0;
        objects[object].work[8] = 0;
        objects[object].work[16] = -1;
        angles_to_vector(objects[object].angle.y, 0, 0xC0000, &objects[object].speed);
    }
    if (check_far(&objects[object].position) < 0 && objects[object].age > 32) {
        free_drone_laser(object);
        free_object_parts(object);
    }
    speed.x = objects[object].speed.x;
    speed.y = objects[object].speed.y;
    speed.z = objects[object].speed.z;
    hit = collide_with_map(&objects[object].position, &speed, 32, 32);
    objects[object].position.x += speed.x;
    objects[object].position.y += speed.y;
    objects[object].position.z += speed.z;
    if ((u32)slSquart((speed.x >> 16) * (speed.x >> 16) + (speed.z >> 16) * (speed.z >> 16)) <= 3 || (hit & 15) == 15) {
        if (objects[object].speed.y > -0x80000)
            objects[object].speed.y -= 0x8000;
    } else if (hit < 0)
        if (objects[object].speed.y <= 0x7FFFF)
            objects[object].speed.y += 0x8000;
    if (objects[object].position.y + objects[object].speed.y > -0x1000000) {
        objects[object].position.y = -0x1000000;
        objects[object].speed.y = 0;
    }
    if (!objects[object].work[8])
        if (!player.form && objects[object].position.y < player.position.y) {
            if (abs(objects[object].position.x - player.position.x) < 0x800000 && abs(objects[object].position.z - player.position.z) < 0x800000) {
                part = new_flyby(40, &objects[object].position, 0, 0);
                if (part >= 0) {
                    objects[object].work[16] = part;
                    objects[part].parent = object;
                    objects[part].angle.y = objects[object].angle.y;
                }
                objects[object].work[8] = 1;
            }
        } else if (abs(objects[object].position.x - player.position.x) < 0x2000000 && abs(objects[object].position.z - player.position.z) < 0x2000000) {
            get_angles_to_player(&objects[object].position, angles);
            new_shots_fan(0, &objects[object].position, 0x8018, angles[0], angles[1], 3);
            objects[object].work[8] = 1;
        }
    if (objects[object].work[16] >= 0) {
        part = objects[object].work[16];
        objects[part].position.x = objects[object].position.x;
        objects[part].position.y = objects[object].position.y;
        objects[part].position.z = objects[object].position.z;
        if (objects[part].step) {
            free_drone_laser(object);
            objects[object].work[16] = -1;
        }
    }
    objects[object].frame ^= 1;
    if (!objects[object].life) {
        objects[object].number = 0;
        free_drone_laser(object);
        part = object;
        do {
            objects[part].argument = 0x2000;
            part = objects[part].after;
        } while (part >= 0);
        scatter_object(object);
    }
}

void obj_target(s8 object)
{
    s8 marker;
    Vector place;

    marker = objects[object].after;
    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8040;
        put_on_ground(object);
        objects[object].position.y -= 0x1A0000;
        objects[object].shape = 0;
        objects[object].radius = 48;
        objects[object].turn_order = 0;
        objects[object].model = 64;
        objects[object].points = 100;
        if ((objects[object].argument >= 0 && target_shield_down[objects[object].argument] == 1) || objects[object].argument < 0)
            objects[object].life = 256;
        else
            objects[object].life = -1;
        objects[object].work[1] = 0;
        if (object_destroyed[objects[object].argument & 255]) {
            objects[object].hit_by &= 0x7FFF;
            free_later_parts(object, 1);
            objects[object].step = 1;
            objects[object].frame = 1;
        } else {
            objects[marker].flags |= 128;
            objects[marker].model = 656;
            objects[marker].color = 0x3980;
            objects[marker].position.x = 0;
            objects[marker].position.y = -0x700000;
            objects[marker].position.z = 0;
            objects[marker].sprite_scale = 0x18000;
            if (objects[object].argument < 0 && targets_left != 1) {
                objects[object].step = 2;
                objects[object].hidden = -1;
                objects[marker].hidden = -1;
            } else {
                objects[object].flags |= 256;
                objects[object].hit_by |= 0x8000;
                if (objects[object].argument >= 0 && !target_shield_down[objects[object].argument])
                    new_object(9, &objects[object].position, objects[object].argument & 255, 1);
            }
        }
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        switch (objects[object].step) {
        case 0:
            objects[marker].position.y = slMulFX(slSin(objects[object].work[0]), 0x40000) - 0x700000;
            objects[object].work[0] += 2048;
            if (objects[object].life < 0 && target_shield_down[objects[object].argument])
                objects[object].life = 256;
            if (!objects[object].life) {
                if (objects[object].argument < 0)
                    new_object(13, &objects[object].position, 0, 0);
                object_destroyed[objects[object].argument & 255] = 1;
                marker = objects[object].after;
                free_later_parts(object, 1);
                objects[marker].flags = 3;
                objects[marker].matrix.place.x = objects[object].position.x;
                objects[marker].matrix.place.y = objects[object].position.y;
                objects[marker].matrix.place.z = objects[object].position.z;
                objects[marker].work[14] = 3;
                objects[marker].argument = 128;
                explode_object(marker);
                objects[object].flags &= ~256;
                objects[object].hit_by &= 0x7FFF;
                objects[object].step = 1;
                objects[object].work[1] = 8;
                objects[object].work[2] = 12;
                objects[object].work[3] = 0;
                targets_left--;
                message_wanted = 1;
                if (targets_left == 1)
                    music_fade_to(2, 32);
                say_line(2, 0);
            }
            break;
        case 1:
            if (objects[object].work[1] && !(objects[object].age & 3)) {
                place.x = objects[object].position.x + ((slRandom() & 127) - 64 << 16);
                place.y = objects[object].position.y - ((slRandom() & 63) + 32 << 16);
                place.z = objects[object].position.z + ((slRandom() & 127) - 64 << 16);
                new_object(15, &place, 0, 1);
                objects[object].work[1]--;
                if (!objects[object].work[1]) {
                    objects[object].frame = 1;
                    if (objects[object].argument < 0)
                        free_object_parts(object);
                }
            }
            break;
        case 2:
            if (targets_left == 1) {
                objects[object].step = 0;
                objects[object].hidden = 0;
                objects[marker].hidden = 0;
                objects[object].flags |= 256;
                objects[object].hit_by |= 0x8000;
            }
            break;
        }
    }
}

void obj_target_shield(s8 object)
{
    Vector unused;
    s32 angle, left, first;

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8100;
        objects[object].hit_by |= 0x8080;
        objects[object].position.y = 0;
        objects[object].shape = 0;
        objects[object].radius = 128;
        objects[object].turn_order = 0;
        objects[object].model = 63;
        objects[object].life = -1;
        object = objects[object].after;
        while (object >= 0) {
            objects[object].flags |= 64;
            objects[object].flags |= 64;
            objects[object].matrix_flags |= 0x8080;
            objects[object].hit_by |= 0x8080;
            objects[object].position.y = -0x200000;
            objects[object].shape = 0;
            objects[object].radius = 16;
            objects[object].turn_order = 2;
            objects[object].model = 62;
            objects[object].points = 20;
            objects[object].life = 16;
            object = objects[object].after;
        }
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        switch (objects[object].step) {
        case 0:
            objects[object].work[0] += 512;
            first = object;
            object = objects[object].after;
            angle = objects[first].work[0];
            left = 0;
            while (object >= 0) {
                if (!objects[object].hidden) {
                    objects[object].position.x = objects[first].position.x + slCos((s16)angle) * 144;
                    objects[object].position.z = objects[first].position.z + slSin((s16)angle) * 144;
                    objects[object].angle.y += 512;
                    if (!objects[object].life) {
                        objects[object].hit_by &= 0x7F7F;
                        objects[object].hidden = -1;
                        new_object(15, &objects[object].position, 0x2000, 1);
                    }
                    left++;
                }
                angle += 0x5555;
                object = objects[object].after;
            }
            if (!left) {
                objects[first].hit_by &= 0x7F7F;
                objects[first].step++;
                objects[first].work[0] = 16;
            }
            break;
        case 1:
            objects[object].hidden = ~objects[object].hidden;
            objects[object].work[0]--;
            if (!objects[object].work[0]) {
                free_object_parts(object);
                target_shield_down[objects[object].argument] = 1;
            }
            break;
        }
    }
}

void obj_searchlight(s8 object)
{
    Point value = {112, 208, 224};

    if (objects[object].flags > 0) {
        objects[object].flags |= -32640;
        put_on_ground(object);
        objects[object].shape = 0;
        objects[object].radius = 1024;
        objects[object].model = 896;
        objects[object].color = (*((s16 *)((u8 *)(&value) + objects[object].argument * 2)) + 1024) | 0x3800;
        objects[object].sprite_flags = 516;
        objects[object].sprite_scale = slRandom() + 0x30000;
        objects[object].turn_order = 0;
        objects[object].work[0] = 0x2000;
        objects[object].work[1] = (slRandom() & 127) | 128;
        objects[object].life = 1;
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        objects[object].work[0] += objects[object].work[1];
        if (objects[object].work[1] > 0) {
            if (objects[object].work[0] > 0x3FFF)
                objects[object].work[1] = -objects[object].work[1];
        } else if (objects[object].work[0] <= 0)
            objects[object].work[1] = -objects[object].work[1];
        objects[object].sprite_angle = objects[object].work[0] - 0x2000;
        if (!objects[object].life)
            free_object_parts(object);
    }
}

void obj_floating_sign(s8 object)
{
    Point value = {72, 74, 76};

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7FC0;
        objects[object].hit_by |= -0x8000;
        put_on_ground(object);
        objects[object].position.y -= 0x400000;
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].height = 512;
        objects[object].turn_order = 2;
        objects[object].model = *((s16 *)((u8 *)(&value) + (objects[object].argument & 15) * 2));
        objects[object].points = 10;
        objects[object].life = 128;
        objects[object].unknown_7A = 128;
        objects[object].work[1] = objects[object].position.y >> 16;
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        switch (objects[object].step) {
        case 0:
            objects[object].position.y = objects[object].work[1] * 0x10000 + slMulFX(slSin(objects[object].work[0]), 0x40000);
            objects[object].work[0] += 2048;
            if (!(objects[object].age & 7))
                objects[object].frame ^= 1;
            objects[object].angle.y += 128;
            if (!objects[object].life)
                objects[object].step++;
            break;
        case 1:
            objects[object].position.y += objects[object].speed.y;
            objects[object].speed.y += 0x10000;
            if (objects[object].position.y > 0 || check_map(&objects[object].position)) {
                objects[object].number = 0;
                explode_object(object);
            }
            break;
        }
    }
}

void obj_ad_balloon(s8 object)
{
    s16 step2;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7FC0;
        objects[object].hit_by |= -0x8000;
        put_on_ground(object);
        objects[object].position.y -= 0x2000000;
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].height = 512;
        objects[object].turn_order = 2;
        objects[object].model = 78;
        objects[object].points = 10;
        objects[object].life = 128;
        objects[object].unknown_7A = 128;
        objects[object].work[1] = objects[object].position.y >> 16;
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        step2 = objects[object].step;
        switch (step2) {
        case 0:
            objects[object].position.y = objects[object].work[1] * 0x10000 + slMulFX(slSin(objects[object].work[0]), 0x40000);
            objects[object].work[0] += 1024;
            objects[object].angle.y += 128;
            if (!objects[object].life)
                objects[object].step++;
            break;
        case 1:
            objects[object].position.y += objects[object].speed.y;
            objects[object].speed.y += 0x10000;
            if (objects[object].position.y > 0 || check_map(&objects[object].position)) {
                objects[object].number = 0;
                explode_object(object);
            }
            break;
        }
    }
}

void obj_blimp(s8 object)
{
    Point value = {81, 82, 83};

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7FC0;
        objects[object].hit_by |= -0x8000;
        objects[object].position.y = -0x2000000;
        objects[object].shape = 0;
        objects[object].radius = 48;
        objects[object].turn_order = 7;
        objects[object].model = *((s16 *)((u8 *)(&value) + (objects[object].argument & 15) * 2));
        objects[object].points = 10;
        objects[object].life = 128;
        objects[object].unknown_7A = 128;
        objects[object].work[1] = objects[object].position.y >> 16;
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        switch (objects[object].step) {
        case 0:
            objects[object].position.y = objects[object].work[1] * 0x10000 + slMulFX(slSin(objects[object].work[0]), 0x40000);
            objects[object].work[0] += 512;
            objects[object].angle.y += 64;
            angles_to_vector(objects[object].angle.y, 0, 0x40000, &objects[object].speed);
            if (!objects[object].life)
                objects[object].step++;
            break;
        case 1:
            if (objects[object].angle.z > -0x2000)
                objects[object].angle.z -= 256;
            objects[object].speed.y += 0x8000;
            if (!(objects[object].age & 3))
                new_object(15, &objects[object].position, 0x3000, 1);
            if (objects[object].position.y > 0) {
                objects[object].number = 0;
                objects[object].speed.y = 0;
                objects[object].argument = 128;
                explode_object(object);
            }
            break;
        }
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        if (!(objects[object].age & 31) && ++objects[object].frame == 3)
            objects[object].frame = 0;
    }
}

void obj_car(s8 object)
{
    s16 step2;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7FC0;
        objects[object].hit_by |= -0x8000;
        objects[object].shape = 0;
        objects[object].radius = 16;
        objects[object].turn_order = 7;
        objects[object].model = objects[object].argument + 84;
        objects[object].points = 0;
        objects[object].life = 32;
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        step2 = objects[object].step;
        switch (step2) {
        case 0:
            if (!objects[object].life) {
                objects[object].number = 0;
                objects[object].hit_by &= 0x7F7F;
                objects[object].step = 1;
                objects[object].speed.y = -slMulFX(slRandom(), 0x80000) - 0x80000;
                objects[object].work[0] = slRandom() & 1;
                objects[object].work[1] = objects[object].position.y >> 16;
                new_object(15, &objects[object].position, 0, 1);
            }
            break;
        case 1:
            objects[object].position.y += objects[object].speed.y;
            objects[object].speed.y += 0x10000;
            if (objects[object].work[0] & 1)
                objects[object].angle.z += 512;
            else
                objects[object].angle.z -= 512;
            if (objects[object].speed.y > 0 && objects[object].position.y >= objects[object].work[1] * 0x10000) {
                objects[object].argument = 0x2000;
                explode_object(object);
            }
            break;
        }
    }
}

void shot_dome_turret(s8 shot)
{
    s32 speed;

    if (shots[shot].flags > 0) {
        shots[shot].flags |= 0x8080;
        shots[shot].radius = 32;
        shots[shot].model = 574;
        shots[shot].color = 0x3900;
        shots[shot].sprite_flags = 0;
        shots[shot].sprite_scale = 0x20000;
        shots[shot].damage = 256;
        speed = (shots[shot].argument & 255) << 16;
        angles_to_vector(shots[shot].angle.y, shots[shot].angle.z, speed, &shots[shot].speed);
    } else
        switch (shots[shot].step) {
        case 0:
            if (++shots[shot].frame == 2) {
                shots[shot].hits |= 128;
                shots[shot].model = 897;
                shots[shot].frame = 0;
                shots[shot].color = 0x3CF0;
                shots[shot].sprite_scale = 0x20000;
                shots[shot].step++;
            }
            break;
        case 1:
            if (check_far_shot(&shots[shot].position) < 0 || shots[shot].hit & 0x8080 || shots[shot].position.y > 0 || check_map(&shots[shot].position))
                shots[shot].flags = 0;
            shots[shot].position.x += shots[shot].speed.x;
            shots[shot].position.y += shots[shot].speed.y;
            shots[shot].position.z += shots[shot].speed.z;
            shots[shot].sprite_angle += 0x2000;
            break;
        }
}
