/* Common objects */
#include "stage.h"

extern Object objects[112];
extern s16 message_wanted, no_new_objects, stage, stage_ending, item_energy, item_weapon, items_made, items_taken;
extern Player player;
extern s32 check_map(), explode_object(), clear_shots(), free_objects_from_kind(), kill_all_objects(), music_fade_out(), music_fade_to();
extern s32 new_object(), say_line(), start_color_fade(), stop_color_fade(), check_far(), free_object(), slMulFX(), slSin(), sound_play_at_2();
extern s32 free_object_parts(), put_on_ground();

void obj_falling(u8 object)
{
    objects[object].position.x += objects[object].speed.x;
    objects[object].position.y += objects[object].speed.y;
    objects[object].position.z += objects[object].speed.z;
    objects[object].speed.y += 0x10000;
    if ((objects[object].speed.y > 0 && objects[object].position.y >= 0) || check_map(&objects[object].position))
        explode_object(object);
}

void obj_boss_start(u8 object)
{
    s16 values[8];
    s16 step2;

    values[0] = 64;
    values[1] = 64;
    values[2] = 64;
    values[3] = 64;
    values[4] = 64;
    values[5] = 64;
    values[6] = 64;
    if (objects[object].flags > 0) {
        if (!stage_ending) {
            objects[object].flags |= -32640;
            clear_shots();
            kill_all_objects();
            no_new_objects = -1;
            objects[object].hidden = -1;
            objects[object].work[0] = 128;
            music_fade_out(96);
        }
    } else {
        step2 = objects[object].step;
        switch (step2) {
        case 0:
            if (!stage_ending && !(--objects[object].work[0])) {
                objects[object].step++;
                objects[object].age = 0xFFFF;
                objects[object].work[0] = 160;
                message_wanted = 5;
                objects[object].work[31] = start_color_fade(4, 50, 0x1032, 8, 0xFFFF, 16);
                music_fade_to(3, 0);
                say_line(3, 0);
            }
            break;
        case 1:
            if (!stage_ending && !(--objects[object].work[0])) {
                free_objects_from_kind(10);
                objects[object].flags = 0;
                new_object((u16)values[stage], &objects[object].position, 0, 0);
                stop_color_fade(objects[object].work[31]);
            }
            break;
        }
    }
}

void obj_item(u8 object)
{
    s16 value2[8][2] = {{640, 416}, {648, 416}, {641, 400}, {642, 400}, {643, 400}, {644, 352}, {645, 352}, {646, 352}};
    s16 argument2, number2;
    u16 value;

    if (objects[object].flags > 0) {
        objects[object].flags |= -32640;
        objects[object].hit_by |= 128;
        if (objects[object].argument == 5) {
            objects[object].argument = player.weapon + 4;
            if (objects[object].argument == 4)
                objects[object].argument = 5;
        }
        objects[object].position.y -= 0x180000;
        objects[object].shape = 0;
        objects[object].radius = 48;
        objects[object].model = value2[objects[object].argument][0];
        objects[object].frame = 0;
        objects[object].color = value2[objects[object].argument][1] | 0x3800;
        objects[object].sprite_flags = 0;
        objects[object].turn_order = 0;
        objects[object].step = 0;
        objects[object].damage = 0;
        objects[object].sprite_scale = 0x20000;
        objects[object].work[8] = objects[object].position.y >> 16;
        objects[object].work[9] = 0;
        objects[object].age = 0;
        objects[object].unknown_7A = 240;
        items_made++;
    } else {
        if (check_far(&objects[object].position) < 0) {
            if (objects[object].number < 0)
                objects[object].number &= 0x7FFF;
            free_object(object);
        }
        objects[object].position.y = objects[object].work[8] * 0x10000 + slMulFX(slSin(objects[object].work[9]), 0x100000);
        objects[object].work[9] += 1024;
        if (objects[object].argument > 4 && !(objects[object].age & 63)) {
            objects[object].argument++;
            if (objects[object].argument > 7)
                objects[object].argument = 5;
            objects[object].model = value2[objects[object].argument][0];
        }
        if ((s8)objects[object].hit < 0) {
            argument2 = objects[object].argument;
            switch (argument2) {
            case 0:
                player.points += 50;
                sound_play_at_2(3, &objects[object].position);
                break;
            case 1:
                player.points += 50;
                sound_play_at_2(3, &objects[object].position);
                break;
            case 2:
                item_energy += 256;
                sound_play_at_2(4, &objects[object].position);
                break;
            case 3:
                item_energy += 512;
                sound_play_at_2(4, &objects[object].position);
                break;
            case 4:
                item_energy += 0x1000;
                sound_play_at_2(4, &objects[object].position);
                break;
            case 5:
                item_weapon = 2;
                sound_play_at_2(3, &objects[object].position);
                break;
            case 6:
                item_weapon = 3;
                sound_play_at_2(3, &objects[object].position);
                break;
            case 7:
                item_weapon = 4;
                sound_play_at_2(3, &objects[object].position);
                break;
            }
            objects[object].flags &= 0x7FFF;
            objects[object].hit_by &= 0x7F7F;
            objects[object].kind = 25;
            objects[object].argument = objects[object].argument;
            items_taken++;
        }
        value = objects[object].unknown_7A;
        if (value && objects[object].number <= 0) {
            if (value <= 31)
                objects[object].hidden = ~objects[object].hidden;
            if (!(--objects[object].unknown_7A)) {
                number2 = objects[object].number;
                if (number2)
                    if (number2 < 0)
                        objects[object].number &= 0x7FFF;
                    else
                        objects[object].number = 0;
                free_object(object);
            }
        }
    }
}

void obj_item_taken(u8 object)
{
    s16 values[8][2];
    s16 number2;

    values[0][0] = 579;
    values[0][1] = 288;
    values[1][0] = 579;
    values[1][1] = 288;
    values[2][0] = 580;
    values[2][1] = 288;
    values[3][0] = 581;
    values[3][1] = 288;
    values[4][0] = 582;
    values[4][1] = 288;
    values[5][0] = 583;
    values[5][1] = 336;
    values[6][0] = 584;
    values[6][1] = 336;
    values[7][0] = 699;
    values[7][1] = 336;
    if (objects[object].flags > 0) {
        objects[object].flags |= -32640;
        objects[object].shape = 0;
        objects[object].radius = 64;
        objects[object].sprite_flags = 0;
        objects[object].hidden = 0;
        objects[object].model = values[objects[object].argument][0];
        objects[object].frame = 0;
        objects[object].color = values[objects[object].argument][1] | 0x3800;
        objects[object].sprite_scale = 0x10000;
        objects[object].work[0] = 16;
    } else {
        objects[object].position.y -= 0x20000;
        if (!(--objects[object].work[0])) {
            number2 = objects[object].number;
            if (number2)
                if (number2 < 0)
                    objects[object].number &= 0x7FFF;
                else
                    objects[object].number = 0;
            free_object(object);
        }
    }
}

void obj_item_box(s8 object)
{
    u8 values[12];
    s16 step2;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7FC0;
        objects[object].hit_by |= -0x8000;
        put_on_ground(object);
        objects[object].position.y -= 0x100000;
        objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = 0x8000));
        objects[object].shape = 0;
        objects[object].radius = 32;
        objects[object].turn_order = 7;
        objects[object].model = 43;
        objects[object].points = 0;
        objects[object].life = 128;
    } else {
        if (check_far(&objects[object].position) < 0)
            free_object_parts(object);
        step2 = objects[object].step;
        switch (step2) {
        case 0:
            if (!objects[object].life) {
                objects[object].step++;
                objects[object].work[0] = 5;
                new_object(15, &objects[object].position, 0, 1);
                if (objects[object].hit < 0)
                    objects[object].work[1] = 1;
            }
            break;
        case 1:
            objects[object].frame++;
            if (!(--objects[object].work[0])) {
                objects[object].number = 0;
                if (!objects[object].work[1])
                    free_object_parts(object);
                else {
                    objects[object].flags &= 0x7FFF;
                    objects[object].kind = 24;
                    if (objects[object].argument)
                        objects[object].argument = 5;
                    else
                        objects[object].argument = 1;
                }
            }
            break;
        }
    }
}

void obj_bomb_flash(s8 object)
{
    Vector unused;

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8000;
        objects[object].shape = 0;
        objects[object].radius = 1024;
        objects[object].hidden = -1;
        objects[object].work[1] = 128;
        return;
    }
    switch (objects[object].step) {
    case 0:
        new_object(79, &objects[object].position, 1, 1);
        if (!(objects[object].age & 3))
            new_object(79, &objects[object].position, 0, 1);
        if (!(--objects[object].work[1])) {
            objects[object].flags |= 128;
            objects[object].model = 576;
            objects[object].sprite_flags = 0;
            objects[object].color = 0x3910;
            objects[object].sprite_scale = 0;
            objects[object].hidden = 0;
            objects[object].step++;
            objects[object].work[0] = 2;
        }
        break;
    case 1:
        objects[object].sprite_scale += objects[object].work[0] * 256;
        if (objects[object].work[0] < 1024)
            objects[object].work[0] += 32;
        if (objects[object].sprite_scale > 0x2FFFFF) {
            objects[object].step++;
            objects[object].model = 512;
            objects[object].color = 0x3900;
            objects[object].sprite_scale = 0;
            objects[object].work[0] = 0;
        }
        break;
    case 2:
        objects[object].sprite_scale += objects[object].work[0] * 256;
        if (objects[object].work[0] < 512)
            objects[object].work[0] += 8;
        if (objects[object].sprite_scale > 0x2FFFFF) {
            objects[object].step++;
            objects[object].work[0] = 0;
        }
        break;
    default:
        objects[object].sprite_scale += objects[object].work[0] * 256;
        objects[object].work[0] -= 8;
        if (objects[object].sprite_scale <= 0)
            objects[object].flags = 0;
        break;
    }
}
