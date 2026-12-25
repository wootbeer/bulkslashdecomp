/* Stage objects */
#include "stage.h"

typedef struct { u16 f0; } Of_strength;
typedef struct { s32 f0; s32 f4; s32 f8; s16 f12; s16 f14; s16 f16; u16 f18; s16 f20; s16 f22; } Of_player_warp;
typedef struct { u16 x, z; s16 to_room, to_elevator; ANGLE angle; } Elevator;
typedef struct { FIXED x, y, z; s16 unknown_0C; ANGLE angle; s16 unknown_10; u16 wanted; s16 unknown_14, unknown_16; } PlayerWarp;
extern Player player;
extern u16 data_0606B8BC, strength, camera, data_06069D66;
extern Object objects[112];
extern s16 highest_y, message_wanted, room, targets_left, stage_result, no_lines;
extern Target targets[16];
extern s8 object_destroyed[];
extern Camera cameras[4];
extern Elevator elevators[7][2];
extern PlayerWarp player_warp;
extern s32 check_map(), get_map_height(), put_on_ground(), free_object_parts(), scatter_object(), say_line(), slMulFX(), slSin(), sound_play();
extern s32 new_flyby(), start_color_offset_fade(), slPushUnitMatrix(), slPopMatrix(), slCalcPoint(), rotate_matrix(), free_all_enemies();
extern s32 clear_shots(), stop_color_fade(), start_masked_color_fade(), start_color_fade(), new_object(), fill_map_heights();
extern void slTranslate(), draw_floor_number(), slLoadTranslate();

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

    if (!data_0606B8BC) {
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

void put_on_ground_if_low(s8 number)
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

void obj_elevator(u8 object)
{
    Vector black = {-255, -255, -255};
    Vector normal = {0, 0, 0};
    s16 i, value, view;
    s32 x, z, distance;

    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x8000;
        objects[object].turn_order = 2;
        objects[object].model = 79;
        objects[object].hidden = 1;
        objects[object].radius = 192;
        objects[object].height = 0;
        objects[object].offset.y = 0x400000;
        objects[object].work[26] = 96;
        objects[object].work[27] = 64;
        objects[object].work[28] = 0;
        objects[object].step = 0;
        objects[object].work[0] = 1;
        objects[object].work[16] = 0;
        objects[object].work[17] = 0;
        objects[object].work[30] = -1;
        objects[object].work[31] = 16;
        objects[object].number = 0;
    } else {
        if (!objects[object].step) {
            value = (objects[object].work[0]) ? (128) : (64);
            x = player.position.x >> 16;
            z = player.position.z >> 16;
            for (i = 0; i < 2; i++) {
                distance = x - elevators[room][i].x;
                if (distance < 0)
                    distance = -distance;
                if (distance < value) {
                    distance = z - elevators[room][i].z;
                    if (distance < 0)
                        distance = -distance;
                    if (distance < value)
                        break;
                }
            }
            if (objects[object].work[0]) {
                if (i > 1)
                    objects[object].work[0] = 0;
            } else if ((room || i) && i < 2) {
                objects[object].work[0] = 1;
                objects[object].step = 1;
                objects[object].age = 0;
                objects[object].work[24] = elevators[room][i].x;
                objects[object].work[25] = elevators[room][i].z;
                objects[object].angle.y = elevators[room][i].angle - 0x4000;
                objects[object].work[27] = -128;
                objects[object].work[8] = 16;
                objects[object].work[16] = elevators[room][i].to_room;
                objects[object].work[17] = elevators[room][i].to_elevator;
            }
        } else {
            view = 1;
            if (objects[object].age == 1) {
                camera = view;
                start_color_offset_fade(0, 83, 8, &normal, &black);
                objects[object].hidden = 0;
                no_lines = 1;
            } else if (objects[object].age == 34) {
                value = objects[object].flags;
                free_all_enemies();
                objects[object].flags = value;
                clear_shots();
                start_color_offset_fade(0, 83, 8, &black, &normal);
                value = objects[object].work[16];
                i = objects[object].work[17];
                player_warp.x = elevators[value][i].x << 16;
                player_warp.y = -0x100000;
                player_warp.z = elevators[value][i].z << 16;
                player_warp.angle = elevators[value][i].angle;
                player_warp.wanted = 1;
                objects[object].work[24] = elevators[value][i].x;
                objects[object].work[25] = elevators[value][i].z;
                objects[object].angle.y = elevators[value][i].angle - 0x4000;
                room = value;
                for (value = 0; value < 16; value++)
                    targets[value].on = 0;
            } else if (objects[object].age == 56)
                objects[object].work[8] = -16;
            else if (objects[object].age == 68) {
                camera = 0;
                objects[object].hidden = 1;
                objects[object].step = 0;
                no_lines = 0;
                objects[object].work[30] = 1;
                objects[object].work[31] = 0;
            }
            if (objects[object].work[8]) {
                objects[object].work[27] += objects[object].work[8];
                if (objects[object].work[8] > 0) {
                    if (objects[object].work[27] >= 0)
                        objects[object].work[8] = 0;
                } else if (objects[object].work[27] <= -128)
                    objects[object].work[8] = 0;
            }
            slPushUnitMatrix();
            slTranslate(objects[object].work[24] << 16, -0x400000, objects[object].work[25] << 16);
            rotate_matrix(objects[object].turn_order, &objects[object].angle);
            slCalcPoint(objects[object].work[26] << 16, objects[object].work[27] << 16, objects[object].work[28] << 16, &objects[object].position);
            slPopMatrix();
            cameras[view].position.x = cameras[0].position.x;
            cameras[view].position.y = cameras[0].position.y;
            cameras[view].position.z = cameras[0].position.z;
            cameras[view].yaw = cameras[0].yaw;
            cameras[view].roll = cameras[0].roll;
            cameras[view].distance = cameras[0].distance;
            cameras[view].height = cameras[0].height;
        }
        if (objects[object].work[30])
            if (objects[object].work[30] > 0)
                if (stage_result || objects[object].work[31] > 48) {
                    draw_floor_number(-1);
                    objects[object].work[30] = 0;
                } else {
                    draw_floor_number(objects[object].work[31]);
                    objects[object].work[31]++;
                }
            else {
                objects[object].work[31]--;
                if (objects[object].work[31] <= 0) {
                    objects[object].work[30] = 1;
                    objects[object].work[31] = 0;
                }
            }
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
        stop_color_fade(data_06069D66);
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
        data_06069D66 = fade;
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
