/* Stage objects */
#include "stage.h"

extern Object objects[112];
extern u8 object_placed[], data_06046FE4[];
extern Shot shots[64];
extern Player player;
extern s16 message_wanted, targets_left;
extern s8 object_destroyed[];
extern void slRotY(), slLoadTranslate(), slPrint(), slUnitTranslate(), slGetTranslate();
extern s32 slRandom(), slPushUnitMatrix(), slPopMatrix(), slCalcPoint(), new_shot(), new_object(), get_angles_to_player(), free_object_parts();
extern s32 explode_object(), check_far(), angles_to_vector(), turn_angle(), put_on_ground(), free_later_parts(), music_fade_to(), say_line();
extern s32 slMulFX(), slSin(), slLocate(), scatter_object(), slTranslate(), fill_map_heights();

void forget_object_place(s8 number2)
{
    s16 object_placed2;

    object_placed2 = objects[number2].number;
    if (object_placed2)
        object_placed[object_placed2]--;
    objects[number2].number = 0;
}

void obj_bomber(s8 number)
{
    Vector unused;
    ANGLE angles[2];
    s16 places[3][3] = {{0, 0, 0}, {-256, 128, -512}, {-256, 128, 512}};
    s16 i, other, next;

    if (objects[number].number)
        object_placed[objects[number].number] = objects[number].parts;
    if (objects[number].flags > 0) {
        get_angles_to_player(&objects[number].position, angles);
        objects[number].angle.y = angles[0];
        i = 0;
        other = number;
        slPushUnitMatrix();
        slLoadTranslate(objects[number].position.x, -0x2800000, objects[number].position.z);
        slRotY((s16)(-objects[number].angle.y));
        while (number >= 0) {
            objects[number].flags = (objects[number].flags & ~4) | 0x8342;
            objects[number].hit_by |= 0x8080;
            objects[number].number = objects[other].number;
            slCalcPoint(places[i][0] << 16, places[i][1] << 16, places[i][2] << 16, &objects[number].position);
            objects[number].shape = 2;
            objects[number].radius = 256;
            objects[number].height = 48;
            objects[number].model = 52;
            objects[number].turn_order = 12;
            objects[number].points = 30;
            objects[number].life = 256;
            objects[number].angle.y = objects[other].angle.y;
            objects[number].root = number;
            objects[number].before = -1;
            objects[number].index = 0;
            next = objects[number].after;
            objects[number].after = -1;
            objects[number].parts = 1;
            objects[number].work[0] = 0;
            objects[number].work[1] = 0;
            angles_to_vector(objects[number].angle.y, 0, 0x100000, &objects[number].speed);
            i++;
            number = next;
        }
        slPopMatrix();
    } else {
        switch (objects[number].step) {
        case 0:
            if (!(objects[number].age & 63))
                objects[number].work[1] = 6;
            if (objects[number].work[1] && !(objects[number].age & 7)) {
                other = new_shot(2, &objects[number].position, 0, objects[number].angle.y, 0);
                if (other >= 0) {
                    shots[other].speed.x = objects[number].speed.x;
                    shots[other].speed.z = objects[number].speed.z;
                }
                objects[number].work[1]--;
            }
            break;
        case 1:
            switch (objects[number].work[0]) {
            case 0:
                if (objects[number].angle.z > -0x2000)
                    objects[number].angle.z -= 256;
                objects[number].speed.y += 0x8000;
                if (!(objects[number].age & 3)) {
                    other = new_object(15, &objects[number].position, 0xB000, 1);
                    if (other >= 0)
                        objects[other].sprite_scale = 0x40000;
                }
                if (objects[number].position.y > 0) {
                    objects[number].position.y = 0;
                    objects[number].speed.y = 0;
                    objects[number].work[0]++;
                    objects[number].work[1] = 16;
                }
                break;
            case 1:
                if (!(objects[number].age & 1)) {
                    other = new_object(15, &objects[number].position, 0x8003, 1);
                    if (other >= 0) {
                        objects[other].sprite_scale = 0x40000;
                        objects[other].work[0] = slRandom();
                        objects[other].work[1] = 0x3800;
                        objects[other].work[2] = 24;
                        objects[other].work[3] = 32;
                        objects[other].work[4] = 64;
                        objects[other].work[5] = 32;
                    }
                }
                if (!(--objects[number].work[1])) {
                    objects[number].argument = 0x8000;
                    objects[number].sprite_scale = 0x40000;
                    forget_object_place(number);
                    explode_object(number);
                    return;
                }
                break;
            }
            break;
        }
        objects[number].position.x += objects[number].speed.x;
        objects[number].position.y += objects[number].speed.y;
        objects[number].position.z += objects[number].speed.z;
        if (check_far(&objects[number].position) < 0 && objects[number].age > 32) {
            forget_object_place(number);
            free_object_parts(number);
        }
        if (!objects[number].life && !objects[number].step) {
            objects[number].number = 0;
            objects[number].step = 1;
            objects[number].work[0] = 0;
        }
    }
}

void obj_flamethrower(s8 number)
{
    Vector unused;
    ANGLE angles[2];
    s8 part;
    s16 state;
    s32 i, dx, dz;

    if (objects[number].flags > 0) {
        objects[number].flags |= 0x8140;
        objects[number].hit_by |= 0x8080;
        put_on_ground(number);
        objects[number].shape = 0;
        objects[number].radius = 32;
        objects[number].turn_order = 2;
        objects[number].model = 60;
        objects[number].points = 80;
        objects[number].life = 256;
        objects[number].position.y -= 0x180000;
        get_angles_to_player(&objects[number].position, angles);
        objects[number].angle.y = angles[0];
        objects[number].work[0] = 0;
        objects[number].work[8] = objects[number].angle.y;
        part = objects[number].after;
        i = 0;
        while (part >= 0) {
            objects[part].flags |= 128;
            objects[part].shape = 0;
            objects[part].radius = 32;
            if (i)
                objects[part].position.y = 0;
            else
                objects[part].position.y = -0x100000;
            objects[part].position.x = 0x400000;
            objects[part].position.z = 0;
            objects[part].parent = i++;
            objects[part].hidden = -1;
            objects[part].model = 554;
            objects[part].color = 288;
            objects[part].sprite_flags = 0;
            objects[part].sprite_scale = 0x20000;
            objects[part].turn_order = 2;
            objects[part].life = -1;
            objects[part].damage = 128;
            objects[part].damage_type = 5;
            part = objects[part].after;
        }
        objects[number].work[31] = i;
    } else {
        if (check_far(&objects[number].position) < 0)
            free_object_parts(number);
        switch (objects[number].step) {
        case 0:
            dx = objects[number].position.x - player.position.x;
            if (dx < 0)
                dx = -dx;
            if (dx <= 0x1FFFFFF) {
                dz = objects[number].position.z - player.position.z;
                if (dz < 0)
                    dz = -dz;
                if (dz <= 0x1FFFFFF) {
                    objects[number].step++;
                    objects[number].work[0] = 0;
                    objects[number].work[1] = 0;
                    objects[number].work[2] = 0;
                    objects[number].work[3] = 1;
                    objects[number].work[5] = 0;
                    objects[number].work[6] = 256;
                }
            }
            break;
        case 1:
            switch (objects[number].work[0]) {
            case 0:
                if (objects[number].work[2] < objects[number].work[31]) {
                    if (!(--objects[number].work[3])) {
                        objects[number].work[0] = 0;
                        objects[number].work[2]++;
                        objects[number].work[3] = 2;
                        part = number;
                        for (i = 0; i < objects[number].work[2]; i++)
                            part = objects[part].after;
                        objects[part].hit_by |= 128;
                        objects[part].hidden = 0;
                        objects[part].angle.y = 0;
                    }
                } else
                    objects[number].work[0]++;
                break;
            case 1:
                dx = objects[number].position.x - player.position.x;
                if (dx < 0)
                    dx = -dx;
                if (dx <= 0x1FFFFFF) {
                    dz = objects[number].position.z - player.position.z;
                    if (dz < 0)
                        dz = -dz;
                    if (dz > 0x1FFFFFF)
                        objects[number].work[0]++;
                } else
                    objects[number].work[0]++;
                part = objects[number].after;
                while (part >= 0) {
                    objects[part].angle.y = objects[number].work[5];
                    part = objects[part].after;
                }
                objects[number].work[5] += objects[number].work[6];
                if (objects[number].work[5] == 0x1000 || objects[number].work[5] == -0x1000)
                    objects[number].work[6] = -objects[number].work[6];
                break;
            case 2:
                if (objects[number].work[2] > 0) {
                    state = objects[number].work[3]--;
                    if (!state) {
                        part = number;
                        for (i = 0; i < objects[number].work[2]; i++)
                            part = objects[part].after;
                        objects[part].hit_by &= 0x7F7F;
                        objects[part].hidden = -1;
                        objects[number].work[2]--;
                        objects[number].work[3] = 8;
                    }
                } else
                    objects[number].step = 0;
                break;
            }
            part = objects[number].after;
            objects[part].position.x = objects[number].work[1] * 0x100000 + 0x500000;
            objects[number].work[1] = (objects[number].work[1] + 1) & 3;
            if (objects[number].work[2])
                for (i = 0; i < objects[number].work[2]; i++) {
                    objects[part].frame = (objects[part].frame + 1) & 3;
                    part = objects[part].after;
                }
            break;
        }
        if (objects[number].step) {
            if (!(objects[number].age & 7)) {
                get_angles_to_player(&objects[number].position, angles);
                objects[number].work[8] = angles[0];
            }
            objects[number].angle.y = turn_angle(objects[number].angle.y, objects[number].work[8], 512);
        }
        if (!objects[number].life) {
            objects[number].number = 0;
            objects[number].argument = 136;
            free_later_parts(number, 1);
            explode_object(number);
        }
    }
}

void obj_target(s8 object3)
{
    s8 object, object2;
    s16 step2;

    object = objects[object3].after;
    if (objects[object3].flags > 0)
        if (object_destroyed[objects[object3].argument & 255])
            free_object_parts(object3);
        else {
            objects[object3].flags |= -0x7FC0;
            put_on_ground(object3);
            objects[object3].shape = 0;
            objects[object3].radius = 32;
            objects[object3].turn_order = 0;
            objects[object3].model = 81;
            objects[object3].points = 100;
            objects[object3].life = 512;
            objects[object3].position.y -= 0x210000;
            objects[object].flags |= 128;
            objects[object].model = 656;
            objects[object].color = 14720;
            objects[object].position.x = 0;
            objects[object].position.y = -0x460000;
            objects[object].position.z = 0;
            objects[object].sprite_scale = 0x18000;
            if (objects[object3].argument < 0 && targets_left != 1) {
                objects[object3].step = 2;
                objects[object3].hidden = -1;
                objects[object].hidden = -1;
            } else {
                objects[object3].flags |= 256;
                objects[object3].hit_by |= -0x8000;
            }
        }
    else {
        if (check_far(&objects[object3].position) < 0)
            free_object_parts(object3);
        step2 = objects[object3].step;
        switch (step2) {
        case 0:
            objects[object].position.y = slMulFX(slSin(objects[object3].work[2]), 0x40000) - 0x460000;
            objects[object3].work[2] += 2048;
            if (!objects[object3].life) {
                objects[object3].step = -1;
                objects[object3].work[0] = 16;
            }
            break;
        case 2:
            if (targets_left == 1) {
                objects[object3].step = 0;
                objects[object3].hidden = 0;
                objects[object].hidden = 0;
                objects[object3].flags |= 256;
                objects[object3].hit_by |= -0x8000;
            }
            break;
        default:
            if (!(objects[object3].age & 1)) {
                object2 = new_object(15, &objects[object3].position, 3, 1);
                if (object2 >= 0) {
                    objects[object2].work[0] = slRandom();
                    objects[object2].work[1] = 0x3800;
                    objects[object2].work[2] = 24;
                    objects[object2].work[3] = 32;
                    objects[object2].work[4] = 64;
                    objects[object2].work[5] = 32;
                }
            }
            if (!(--objects[object3].work[0])) {
                new_object(24, &objects[object3].position, 3, 0);
                if (objects[object3].argument < 0)
                    new_object(13, &objects[object3].position, 0, 0);
                object_destroyed[objects[object3].argument & 255] = 1;
                objects[object3].argument = 0;
                free_later_parts(object3, 1);
                explode_object(object3);
                targets_left--;
                message_wanted = 1;
                if (targets_left == 1)
                    music_fade_to(2, 32);
                say_line(2, 0);
            }
            break;
        }
    }
}

void obj_signboard(s8 object)
{
    s16 value[4][4] = {{12, 71, 16, -2}, {12, 73, 16, -2}, {12, 75, 16, -2}, {12, 76, 16, -2}};

    if ((objects[object].argument & 15) > 5)
        slPrint(data_06046FE4, slLocate(10, 10));
    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7FC0;
        objects[object].hit_by |= -0x8000;
        put_on_ground(object);
        objects[object].position.y -= value[objects[object].argument & 15][0] * 0x10000;
        objects[object].shape = 0;
        objects[object].radius = value[objects[object].argument & 15][2];
        objects[object].turn_order = 7;
        objects[object].model = value[objects[object].argument & 15][1];
        objects[object].points = 0;
        objects[object].life = 16;
        objects[object].work[1] = value[objects[object].argument & 15][3];
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        switch (objects[object].step) {
        case 1:
            objects[object].position.x += objects[object].speed.x;
            objects[object].position.y += objects[object].speed.y;
            objects[object].position.z += objects[object].speed.z;
            objects[object].speed.y += 0x10000;
            if (!(objects[object].work[0] & 1))
                objects[object].angle.y += 0x2000;
            else
                objects[object].angle.y -= 0x2000;
            if (!(objects[object].work[0] & 2))
                objects[object].angle.z += 0x2000;
            else
                objects[object].angle.z -= 0x2000;
            if (objects[object].speed.y > 0 && objects[object].position.y >= objects[object].work[1] * 0x10000) {
                objects[object].step++;
                objects[object].position.y = objects[object].work[1] * 0x10000;
            }
            break;
        case 2:
            if (objects[object].angle.z != 0x4000)
                if (!(objects[object].work[0] & 2))
                    objects[object].angle.z += 0x2000;
                else
                    objects[object].angle.z -= 0x2000;
            else {
                objects[object].argument = 0x2000;
                explode_object(object);
            }
            break;
        }
        if (!objects[object].life && !objects[object].step) {
            objects[object].number = 0;
            objects[object].hit_by &= 0x7F7F;
            objects[object].step = 1;
            objects[object].speed.x = slMulFX(slRandom(), 0x80000) - 0x40000;
            objects[object].speed.y = -slMulFX(slRandom(), 0x80000) - 0x80000;
            objects[object].speed.z = slMulFX(slRandom(), 0x80000) - 0x40000;
            objects[object].work[0] = slRandom() & 3;
        }
    }
}

void obj_floating_sign(s8 number)
{
    s16 signs[2][3] = {{0, 72, 32}, {0, 80, 32}};

    if (objects[number].flags > 0) {
        objects[number].flags |= 0x8040;
        objects[number].hit_by |= 0x8000;
        if (objects[number].argument >= 0)
            objects[number].position.y = -0x800000;
        objects[number].shape = 0;
        objects[number].radius = signs[objects[number].argument & 15][2];
        objects[number].turn_order = 2;
        objects[number].model = signs[objects[number].argument & 15][1];
        objects[number].points = 10;
        objects[number].life = 128;
        objects[number].unknown_7A = 128;
        objects[number].work[1] = objects[number].position.y >> 16;
    } else {
        if (check_far(&objects[number].position) < 0)
            free_object_parts(number);
        objects[number].position.y = (objects[number].work[1] << 16) + slMulFX(slSin(objects[number].work[0]), 0x40000);
        objects[number].work[0] += 2048;
        if (!objects[number].step) {
            if (!(objects[number].unknown_7A--)) {
                objects[number].step = 1;
                objects[number].work[2] = objects[number].angle.y + 0x4000;
            }
        } else {
            objects[number].angle.y += 512;
            if (objects[number].angle.y == objects[number].work[2]) {
                objects[number].step = 0;
                objects[number].unknown_7A = 128;
            }
        }
        if (!objects[number].life) {
            objects[number].number = 0;
            objects[number].work[0] = objects[number].angle.y - 0x4000;
            objects[number].work[1] = 0;
            objects[number].work[2] = 8;
            objects[number].work[8] = objects[number].angle.y + 0x4000;
            objects[number].work[9] = 0;
            objects[number].work[10] = 8;
            objects[number].argument = 0x2005;
            scatter_object(number);
        }
    }
}

void obj_bridge(s8 number)
{
    Vector place;
    s32 i;

    if (objects[number].flags > 0) {
        objects[number].flags |= 0x8040;
        objects[number].hit_by |= 0x8000;
        objects[number].shape = 2;
        objects[number].radius = 112;
        objects[number].height = 16;
        objects[number].turn_order = 6;
        objects[number].model = 77;
        objects[number].points = 100;
        objects[number].life = 128;
        objects[number].position.x &= -0x100000;
        objects[number].position.y &= -0x100000;
        objects[number].position.z &= -0x100000;
        objects[number].position.y -= 0x100000;
        i = (-0x100000 - objects[number].position.y >> 16 << 4) & 0x7F00;
        if (!(objects[number].angle.y & 0x4000))
            fill_map_heights(objects[number].position.x - 0x700000, objects[number].position.z - 0x180000, 14, 3, i | 2);
        else
            fill_map_heights(objects[number].position.x - 0x180000, objects[number].position.z - 0x700000, 3, 14, i | 2);
    } else {
        if (check_far(&objects[number].position) < 0) {
            if (!(objects[number].angle.y & 0x4000))
                fill_map_heights(objects[number].position.x - 0x700000, objects[number].position.z - 0x180000, 14, 3, 0);
            else
                fill_map_heights(objects[number].position.x - 0x180000, objects[number].position.z - 0x700000, 3, 14, 0);
            free_object_parts(number);
        }
        switch (objects[number].step) {
        case 0:
            if (!objects[number].life) {
                if (!(objects[number].angle.y & 0x4000))
                    fill_map_heights(objects[number].position.x - 0x700000, objects[number].position.z - 0x180000, 14, 3, 0);
                else
                    fill_map_heights(objects[number].position.x - 0x180000, objects[number].position.z - 0x700000, 3, 14, 0);
                slPushUnitMatrix();
                slRotY((s16)(-objects[number].angle.y));
                slTranslate(0x600000, 0, 0);
                slGetTranslate(&place);
                place.x += objects[number].position.x;
                place.y += objects[number].position.y;
                place.z += objects[number].position.z;
                new_object(15, &place, 0x2000, 1);
                slUnitTranslate(0);
                slTranslate(-0x600000, 0, 0);
                slGetTranslate(&place);
                place.x += objects[number].position.x;
                place.y += objects[number].position.y;
                place.z += objects[number].position.z;
                new_object(15, &place, 0x2000, 1);
                slPopMatrix();
                objects[number].step = 1;
            }
            break;
        case 1:
            objects[number].position.y += objects[number].speed.y;
            if (objects[number].speed.y < 0x80000)
                objects[number].speed.y += 0x8000;
            if (objects[number].position.y >= 0) {
                objects[number].argument = 0;
                explode_object(number);
                slPushUnitMatrix();
                slTranslate(objects[number].position.x, objects[number].position.y, objects[number].position.z);
                slRotY((s16)(-objects[number].angle.y));
                slTranslate(-0x700000, 0x100000, 0);
                for (i = 0; i < 4; i++) {
                    slGetTranslate(&place);
                    new_object(15, &place, slRandom() & 3, 1);
                    slTranslate(0x400000, 0, 0);
                }
                slPopMatrix();
            }
            break;
        }
    }
}

void obj_rocket_tank(s8 object)
{
    s16 step2;
    s32 y2;
    Vector place;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7FC0;
        objects[object].hit_by |= -0x8000;
        put_on_ground(object);
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].turn_order = 2;
        objects[object].model = 78;
        objects[object].points = 5;
        objects[object].life = 64;
        objects[object].work[0] = 0;
        objects[object].position.y -= 0x180000;
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        step2 = objects[object].step;
        switch (step2) {
        case 0:
            if (!objects[object].life) {
                objects[object].number = 0;
                objects[object].step = 1;
                objects[object].age = 0xFFFF;
            }
            break;
        case 1:
            objects[object].position.y += objects[object].speed.y;
            objects[object].angle.y += objects[object].work[0];
            y2 = objects[object].speed.y;
            if (y2 > -0x100000)
                objects[object].speed.y = y2 - 0x2000;
            if (objects[object].work[0] <= 4095)
                objects[object].work[0] += 128;
            if (!(objects[object].age & 3)) {
                place.x = objects[object].position.x;
                place.y = objects[object].position.y + 0x180000;
                place.z = objects[object].position.z;
                new_object(15, &place, 0x3000, 1);
            }
            if (objects[object].position.y < -0x2580000) {
                objects[object].argument = 0;
                explode_object(object);
            }
            break;
        }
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
        objects[object].model = objects[object].argument + 91;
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

void obj_sailboat(s8 object)
{
    s16 step2;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7FC0;
        objects[object].hit_by |= -0x8000;
        objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = 0x18000));
        objects[object].shape = 0;
        objects[object].radius = 16;
        objects[object].turn_order = 6;
        objects[object].model = objects[object].argument + 88;
        objects[object].points = 0;
        objects[object].life = 16;
        objects[object].work[0] = slRandom();
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        step2 = objects[object].step;
        switch (step2) {
        case 0:
            objects[object].offset.y = slSin(objects[object].work[0]) * 2;
            objects[object].work[0] += 1024;
            break;
        case 1:
            if (objects[object].work[0])
                objects[object].angle.x += 2048;
            else
                objects[object].angle.x -= 2048;
            if (!(--objects[object].work[1])) {
                objects[object].argument = 0x4000;
                explode_object(object);
            }
            break;
        }
        if (!objects[object].life && !objects[object].step) {
            objects[object].number = 0;
            objects[object].hit_by &= 0x7F7F;
            objects[object].step = 1;
            objects[object].work[0] = slRandom() & 1;
            objects[object].work[1] = 8;
        }
    }
}
