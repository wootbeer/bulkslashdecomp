/* Stage objects */
#include "stage.h"

typedef struct { s16 parent, shape; s16 radius, height; s16 life; s16 turn_order; s16 model; s16 x, y, z; } GatePart;
extern Player player;
extern u16 boss5_hall, strength, boss_door_fade;
extern Object objects[112];
extern s16 highest_y, message_wanted, room, targets_left;
extern Target targets[16];
extern s8 object_destroyed[];
extern s32 check_map(), angles_to_vector(), get_map_height(), put_on_ground(), free_object_parts(), scatter_object(), say_line(), slMulFX();
extern s32 slSin(), sound_play(), new_flyby(), stop_color_fade(), start_masked_color_fade(), start_color_fade(), slPushUnitMatrix();
extern s32 slPopMatrix(), slCalcPoint(), rotate_matrix(), new_object(), fill_map_heights();
extern u32 slSquart();
extern void slLoadTranslate();

void set_vector(Vector *x_y_z, s32 number)
{
    x_y_z->z = number;
    x_y_z->y = number;
    x_y_z->x = number;
}

s32 check_far_in_room(position2)
    Vector *position2;
{
    s32 dx, dz;

    if (!boss5_hall) {
        dx = position2->x - player.position.x;
        if (dx < 0)
            dx = -dx;
        if (dx <= 0x5800000) {
            dz = position2->z - player.position.z;
            if (dz < 0)
                dz = -dz;
            if (dz <= 0x5800000)
                return 0;
            return -1;
        }
        return -1;
    }
    return 0;
}

void forget_object(object, argument)
    s32 object;
    u16 argument;
{
    do {
        objects[object].number = 0;
        objects[object].argument = argument;
        object = objects[object].after;
    } while (object >= 0);
}

s32 put_on_wall(object)
    u8 object;
{
    s16 ways[4][2] = {{-16, 0}, {0, -16}, {16, 0}, {0, 16}};
    Vector place;
    s32 distance, way, x, z, i;

    objects[object].position.y &= -0x100000;
    place.y = objects[object].position.y;
    way = (objects[object].angle.y >> 14) & 3;
    for (distance = 1; distance <= 4; distance++) {
        for (i = 0; i <= 3; i++) {
            x = ways[way][0] * distance * 0x10000;
            z = ways[way][1] * distance * 0x10000;
            place.x = x + objects[object].position.x;
            place.z = z + objects[object].position.z;
            if (check_map(&place))
                break;
            way = (way + 1) & 3;
        }
        if (i <= 3)
            break;
    }
    if (i <= 3) {
        objects[object].position.x += x;
        if (x < 0)
            objects[object].position.x += 0x100000;
        objects[object].position.z += z;
        if (z < 0)
            objects[object].position.z += 0x100000;
        objects[object].angle.y = way << 14;
        i = 1;
    } else
        i = 0;
    objects[object].position.x &= -0x100000;
    objects[object].position.z &= -0x100000;
    return i;
}

s32 distance_to_wall(from, yaw, pitch)
    Vector *from;
    s16 yaw;
    s16 pitch;
{
    s32 i;
    Vector place, step;
    Point away;

    angles_to_vector(yaw, pitch, 0x100000, &step);
    place.x = from->x;
    place.y = from->y;
    place.z = from->z;
    for (i = 0; i <= 31; i++) {
        place.x = place.x + step.x;
        place.y += step.y;
        place.z += step.z;
        if (check_map(&place))
            break;
    }
    if (step.x < 0)
        place.x = place.x - step.x;
    if (step.y < 0)
        place.y -= step.y;
    if (step.z < 0)
        place.z -= step.z;
    away.x = (u32)((place.x & -0x100000) - from->x) >> 16;
    away.y = (u32)((place.y & -0x100000) - from->y) >> 16;
    away.z = (u32)((place.z & -0x100000) - from->z) >> 16;
    return slSquart((s16)away.x * (s16)away.x + (s16)away.y * (s16)away.y + (s16)away.z * (s16)away.z) * 0x10000;
}

void put_on_ceiling(Vector *position)
{
    s32 height;

    position->x &= -0x100000;
    position->z &= -0x100000;
    height = (u32)(get_map_height(position) & 0x7F00) >> 4;
    if (!height || position->y >> 16 > height)
        height = -highest_y;
    position->y = -height * 0x10000;
}

void put_on_ground_if_low(number)
    s8 number;
{
    s32 height;

    height = get_map_height(&objects[number].position);
    if (height && objects[number].position.y >= ((height & 0x7F00) >> 8) * 0x10000)
        put_on_ground(number);
}

void do_nothing(void)
{

}

void do_nothing_2(void)
{

}

void forget_object_root(u8 number2)
{
    objects[(u8)objects[number2].root].number = 0;
}

void obj_drum(u8 object)
{
    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x8000;
        objects[object].hit_by |= -0x8000;
        objects[object].shape = 0;
        objects[object].radius = 24;
        objects[object].life = 16;
        objects[object].model = 78;
        put_on_ground_if_low((s8)object);
        objects[object].position.y -= 0xC0000;
    }
    if ((s16)check_far_in_room(&objects[object].position))
        free_object_parts(object);
    else if (!objects[object].life) {
        objects[object].number = 0;
        objects[object].turn_order = 9;
        scatter_object(object);
    }
}

void obj_keycard(u8 object)
{
    s32 target;

    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x7F00;
        objects[object].hit = 0;
        objects[object].hit_by |= 128;
        objects[object].turn_order = 2;
        objects[object].shape = 0;
        objects[object].radius = 28;
        objects[object].life = 1;
        objects[object].damage = 0;
        objects[object].model = 64;
        objects[object].frame = 0;
        objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = 0x18000));
        objects[object].work[0] = 0;
        objects[object].work[1] = room;
        for (target = 0; target < 16; target++)
            targets[target].on = 0;
        target = objects[object].work[1];
        targets[target].on = 1;
        targets[target].number = target;
        targets[target].x = objects[object].position.x;
        targets[target].unknown_08 = objects[object].position.y;
        targets[target].z = objects[object].position.z;
    }
    objects[object].offset.y = slMulFX(slSin(objects[object].work[0]), 0x40000);
    objects[object].work[0] += 2048;
    objects[object].angle.y += 1024;
    if (objects[object].hit & 128) {
        object_destroyed[objects[object].work[1]]++;
        targets[objects[object].work[1]].on = 0;
        targets_left--;
        message_wanted = 2;
        say_line(2, 0);
        sound_play(3);
        objects[object].number = 0;
        free_object_parts(object);
    }
    if (objects[object].work[1] != room)
        free_object_parts(object);
}

void obj_disc_launcher(u8 object)
{
    s8 part, seen;
    Vector distance;

    part = objects[object].after;
    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x7EA0;
        objects[object].hit_by |= -0x7F80;
        objects[object].shape = 1;
        objects[object].radius = 40;
        objects[object].height = 16;
        objects[object].life = 256;
        objects[part].radius = 40;
        objects[object].points = 100;
        objects[object].model = 54;
        objects[part].model = 54;
        objects[part].flags |= 64;
        objects[part].turn_order = 3;
        objects[part].angle.z = -0x8000;
        objects[object].offset.y = (objects[part].offset.y = 0xA0000);
        objects[part].position.x = (objects[part].position.y = (objects[part].position.z = 0));
        objects[object].argument &= ~0xF8;
        if (!(objects[object].argument & 7))
            objects[object].argument |= 4;
        objects[object].age = 512;
    }
    if (!objects[object].step) {
        if (objects[object].age > 512) {
            seen = 0;
            distance.x = abs(player.position.x - objects[object].position.x);
            distance.z = abs(player.position.z - objects[object].position.z);
            if ((distance.x < 0x800000 && distance.z < 0x2000000) || (distance.z < 0x800000 && distance.x < 0x2000000) || (distance.z < (strength >> 7) + 128 << 16 && distance.x < (strength >> 7) + 128 << 16))
                seen++;
            if (seen) {
                objects[object].step++;
                objects[object].age = 0;
                objects[object].work[16] = objects[object].argument & 15;
            }
        }
    } else if (objects[object].age >= 16 && objects[object].age < 144) {
        if (!(objects[object].age & 7)) {
            new_flyby(35, &objects[object].position, 0, 0);
            if (--objects[object].work[16] < 0)
                objects[object].age = 256;
        }
    } else if (objects[object].age < 64) {
        objects[object].offset.y += 0x8000;
        objects[part].offset.y = objects[object].offset.y;
        objects[object].height = 24;
    } else {
        objects[object].offset.y -= 0x8000;
        objects[part].offset.y = objects[object].offset.y;
        if (objects[object].offset.y <= 0xA0000) {
            objects[object].height = 16;
            objects[object].step = 0;
        }
    }
    if ((s16)check_far_in_room(&objects[object].position) < 0)
        free_object_parts(object);
    else if (!objects[object].life) {
        forget_object(object, 0);
        scatter_object(object);
    }
}

void obj_crusher(u8 object)
{
    s32 dx, y2;
    s16 life2;
    Vector place;

    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x7FC0;
        objects[object].hit_by |= 128;
        objects[object].shape = 1;
        objects[object].radius = 42;
        objects[object].height = 4;
        objects[object].life = -1;
        objects[object].damage = 16;
        objects[object].model = 61;
        put_on_ceiling(&objects[object].position);
        objects[object].position.y += 0x40000;
        objects[object].work[0] = (u32)objects[object].position.y >> 16;
        objects[object].scale.x = (objects[object].scale.z = 0x18000);
    }
    if (!objects[object].step) {
        if (objects[object].age > 64) {
            dx = player.position.x - objects[object].position.x;
            if (dx < 0)
                dx = -dx;
            place.x = dx;
            dx = player.position.z - objects[object].position.z;
            if (dx < 0)
                dx = -dx;
            place.z = dx;
            if (place.x < 0x600000 && place.z < 0x600000) {
                objects[object].step++;
                objects[object].age = 0;
                objects[object].speed.y = 0x40000;
            }
        }
    } else {
        if (objects[object].age <= 255) {
            y2 = objects[object].speed.y;
            if (y2 <= 0xBFFFF) {
                objects[object].speed.y = y2 + 0x8000;
                objects[object].damage = ((u32)(y2 + 0x8000) >> 16) * 16;
            }
            if (check_map(&objects[object].position) || objects[object].hit & 128) {
                objects[object].speed.y = -0x40000;
                objects[object].age = 256;
                objects[object].damage = 16;
            }
        } else if (objects[object].position.y < objects[object].work[0] * 0x10000) {
            objects[object].step = 0;
            objects[object].speed.y = 0;
            objects[object].position.y = objects[object].work[0] * 0x10000;
        }
        objects[object].position.y += objects[object].speed.y;
    }
    if ((s16)check_far_in_room(&objects[object].position) < 0)
        free_object_parts(object);
    else {
        life2 = objects[object].life;
        if (!life2) {
            forget_object(object, 0);
            objects[object].work[0] = 0;
            scatter_object(object);
            objects[object].speed.y = life2;
        }
    }
}

void obj_spike_gate(u8 object)
{
    GatePart parts[3] = {{0, 1, 16, 24, 128, 2, 62, 0, 0, 0}, {0, 1, 16, 24, 128, 2, 62, 120, 0, 0}, {0, 2, 36, 32, 128, 1, 63, 60, 20, -32}};
    Vector offset;
    s16 part, i;
    s32 x, z;

    if (objects[object].flags >= 0) {
        objects[object].work[16] = (u32)objects[object].position.x >> 16;
        objects[object].work[17] = (u32)objects[object].position.z >> 16;
        angles_to_vector(objects[object].angle.y, 0, -0x3C0000, &offset);
        objects[object].position.x += offset.x;
        objects[object].position.z += offset.z;
        objects[object].flags |= -0x7EA0;
        objects[object].hit_by |= -0x7F80;
        put_on_ground_if_low((s8)object);
        objects[object].position.y -= 0x180000;
        part = objects[object].after;
        objects[part].flags |= 0x160;
        objects[part].hit_by |= -0x7F80;
        objects[part].angle.y = -0x8000;
        part = objects[part].after;
        objects[part].flags |= 64;
        objects[part].offset.z = 0x200000;
        objects[part].middle.z = 32;
        objects[part].scale.x = (objects[part].scale.z = 0x18000);
        objects[object].work[8] = part;
        part = object;
        for (i = 0; i < 3; i++) {
            objects[part].parent = parts[i].parent;
            objects[part].shape = parts[i].shape;
            objects[part].radius = parts[i].radius;
            objects[part].height = parts[i].height;
            objects[part].life = parts[i].life;
            objects[part].points = 30;
            objects[part].turn_order = parts[i].turn_order;
            objects[part].model = parts[i].model;
            if (i) {
                objects[part].position.x = parts[i].x << 16;
                objects[part].position.y = parts[i].y << 16;
                objects[part].position.z = parts[i].z << 16;
            }
            part = objects[part].after;
        }
    }
    if (!objects[object].step) {
        x = (player.position.x >> 16) - objects[object].work[16];
        if (x < 0)
            x = -x;
        if (x < 128) {
            z = (player.position.z >> 16) - objects[object].work[17];
            if (z < 0)
                z = -z;
            if (z < 128) {
                part = objects[object].work[8];
                objects[object].step = 1;
                objects[object].age = 0;
                objects[part].hit_by |= 128;
                objects[part].damage = 256;
            }
        }
    } else {
        part = objects[object].work[8];
        if (objects[object].age < 16) {
            if (objects[part].angle.x < 0x4000)
                objects[part].angle.x += 0x1000;
        } else if (objects[object].age > 63) {
            objects[part].damage = 16;
            if (objects[part].angle.x > 0)
                objects[part].angle.x -= 512;
            if (!objects[part].angle.x) {
                objects[object].step = 0;
                objects[part].hit_by &= ~128;
            }
        }
        if (objects[part].hit & 128)
            objects[part].damage = 16;
    }
    part = objects[object].after;
    if ((s16)check_far_in_room(&objects[object].position) < 0)
        free_object_parts(object);
    else if (!objects[object].life || !objects[part].life) {
        forget_object(object, 0);
        scatter_object(object);
    }
}

void obj_idle_machine(u8 object3)
{
    Vector unused;
    s16 object, object2;

    if (objects[object3].flags >= 0) {
        objects[object3].flags |= -0x7EA0;
        objects[object3].hit_by |= -32640;
        objects[object3].turn_order = 2;
        objects[object3].shape = 1;
        objects[object3].radius = 16;
        objects[object3].height = 24;
        objects[object3].life = 128;
        objects[object3].position.y = -0x200000;
        objects[object3].model = 65;
        object = objects[object3].after;
        objects[object].flags |= 64;
        objects[object].model = 66;
        objects[object].position.x = -0x80000;
        objects[object].position.y = 0x180000;
        objects[object].position.z = -0x140000;
        object2 = objects[object].after;
        objects[object2].flags |= 64;
        objects[object2].model = 67;
        objects[object2].position.x = -0x80000;
        objects[object2].position.y = 0x180000;
        objects[object2].position.z = 0x140000;
    }
    if ((s16)check_far_in_room(&objects[object3].position) < 0)
        free_object_parts(object3);
    else if (!objects[object3].life) {
        forget_object(object3, 0);
        scatter_object(object3);
    }
}

void obj_boss_door(u8 object)
{
    Vector place = {0x2A000000, 0, 0x14000000};
    s16 i;
    s32 x, z, colors, bit, fade;

    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x8000;
        objects[object].turn_order = 2;
        objects[object].model = 79;
        objects[object].hidden = 0;
        objects[object].radius = 192;
        objects[object].height = 0;
        objects[object].offset.y = 0x400000;
        objects[object].work[24] = (u32)objects[object].position.x >> 16;
        objects[object].work[25] = (u32)objects[object].position.z >> 16;
        objects[object].work[26] = 32;
        objects[object].work[27] = 0;
        objects[object].work[28] = 0;
        objects[object].step = 0;
        objects[object].angle.y = -0x8000;
        objects[object].work[16] = 1;
        objects[object].work[17] = room;
        fill_map_heights(objects[object].work[24] - 24 << 16, objects[object].work[25] - 56 << 16, 4, 8, 63);
        stop_color_fade(boss_door_fade);
        start_color_fade(0, 0x16FA, 0x16FA, 5, 0x83E0, 0);
        start_color_fade(0, 0x6FA, 0x6FA, 5, 0x801F, 0);
        colors = 1;
        bit = 32;
        for (i = 0; i < 5; i++) {
            if (!object_destroyed[i])
                colors |= bit;
            bit >>= 1;
        }
        fade = start_masked_color_fade(0x6F0, 0x16F0, 16, 0x8000, 32, colors);
        boss_door_fade = fade;
    }
    switch (objects[object].step) {
    case 0:
        x = (player.position.x >> 16) - objects[object].work[24];
        if (x < 0)
            x = -x;
        if (x < 64) {
            z = (player.position.z >> 16) - objects[object].work[25];
            if (z < 0)
                z = -z;
            if (z < 64) {
                for (i = 0; i < 5; i++) {
                    if (!object_destroyed[i])
                        break;
                }
                if (i > 4) {
                    objects[object].step++;
                    objects[object].age = 0;
                }
            }
        }
        break;
    case 1:
        if (objects[object].age <= 8) {
            objects[object].work[27] -= 16;
            objects[object].work[16] = 1;
            if (objects[object].age == 8) {
                objects[object].hidden = 1;
                fill_map_heights(objects[object].work[24] - 24 << 16, objects[object].work[25] - 56 << 16, 4, 8, 0x83F);
            }
        } else {
            objects[object].age = 256;
            if (abs((player.position.x >> 16) - objects[object].work[24]) > 64 || abs((player.position.z >> 16) - objects[object].work[25]) > 64)
                if ((player.position.x >> 16) - objects[object].work[24] > 0) {
                    objects[object].step++;
                    objects[object].age = 0;
                    objects[object].angle.y = 0;
                    objects[object].hidden = 0;
                    fill_map_heights(objects[object].work[24] - 24 << 16, objects[object].work[25] - 56 << 16, 4, 8, 63);
                }
        }
        break;
    case 2:
        objects[object].work[27] += 16;
        objects[object].work[16] = 1;
        if (objects[object].age == 8) {
            objects[object].step++;
            i = objects[object].flags;
            free_object_parts(object);
            objects[object].flags = i;
            message_wanted = 3;
            new_object(13, &place, 0, 0);
        }
        break;
    }
    if (objects[object].work[16]) {
        slPushUnitMatrix();
        slLoadTranslate(objects[object].work[24] << 16, -0x400000, objects[object].work[25] << 16);
        rotate_matrix(objects[object].turn_order, &objects[object].angle);
        slCalcPoint(objects[object].work[26] << 16, objects[object].work[27] << 16, objects[object].work[28] << 16, &objects[object].position);
        slPopMatrix();
    }
    if (objects[object].work[17] != room)
        free_object_parts(object);
}
