/* Common objects */
#include "stage.h"

extern Object objects[112];
extern s16 message_wanted, no_new_objects, stage, stage_ending, navigator, demo, talk_request, item_energy, item_weapon, items_made, items_taken;
extern u16 navigators_cleared_count;
extern u8 navigators_cleared[];
extern Player player;
extern s32 sound_play_at_2(), slRandom(), slMulFX(), free_object(), check_far(), angles_to_vector(), check_map(), explode_object(), clear_shots();
extern s32 free_objects_from_kind(), kill_all_objects(), music_fade_out(), music_fade_to(), new_object(), say_line(), start_color_fade();
extern s32 stop_color_fade(), slSin(), put_on_ground(), free_object_parts();

void obj_explosion(u8 number)
{
    struct 
{ s16 model; s16 color; s16 count; u16 sound; } kinds[5] = { { 0x200, 0x100, 9, 28}, { 0x209, 0x100, 8, 27}, { 0x211, 0x100, 8, 26}, { 0x219, 0x100, 8, 25}, { 0x2B0, 0x1B0, 4, 0}};
    Vector vector;
    s32 kind;
    s16 swap, count;

    if (check_far(&objects[number].position) < 0)
        free_object(number);
    if (objects[number].flags > 0) {
        if (objects[number].argument & 0x70) {
            objects[number].argument -= 0x10;
            return;
        }
        objects[number].work[29] = objects[number].flags & 0x80;
        objects[number].flags |= 0x8080;
        objects[number].hit_by = 0;
        objects[number].work[6] = objects[number].model;
        kind = ((objects[number].argument & 0x7F00) >> 12) & 15;
        objects[number].model = kinds[kind].model;
        objects[number].work[7] = objects[number].frame;
        objects[number].frame = 0;
        objects[number].color = kinds[kind].color | 0x3800;
        if (!(~objects[number].argument & 0x4000))
            objects[number].sprite_flags |= 0x200;
        else
            objects[number].sprite_flags = slRandom() & 3;
        if (objects[number].argument >= 0)
            objects[number].sprite_scale = 0x20000;
        if (kinds[kind].sound)
            sound_play_at_2(kinds[kind].sound, &objects[number].position);
        if (objects[number].argument & 4) {
            objects[number].speed.x = objects[number].position.x;
            objects[number].speed.y = objects[number].position.y;
            objects[number].speed.z = objects[number].position.z;
        }
        objects[number].work[24] = kinds[kind].count;
        swap = ((objects[number].argument & 0xF00) >> 8) + 1;
        objects[number].work[25] = (objects[number].work[26] = swap);
        objects[number].work[28] = 0;
        if (objects[number].argument & 1) {
            angles_to_vector(objects[number].work[0], objects[number].work[1], objects[number].work[2] << 16, &vector);
            objects[number].work[16] = vector.x >> 11;
            objects[number].work[17] = vector.y >> 11;
            objects[number].work[18] = vector.z >> 11;
            if (objects[number].argument & 4) {
                angles_to_vector(objects[number].work[8], objects[number].work[9], objects[number].work[10] << 16, &vector);
                objects[number].work[20] = vector.x >> 11;
                objects[number].work[21] = vector.y >> 11;
                objects[number].work[22] = vector.z >> 11;
                swap = objects[number].work[16];
                objects[number].work[16] = objects[number].work[20];
                objects[number].work[20] = swap;
                swap = objects[number].work[17];
                objects[number].work[17] = objects[number].work[21];
                objects[number].work[21] = swap;
                swap = objects[number].work[18];
                objects[number].work[18] = objects[number].work[22];
                objects[number].work[22] = swap;
            }
        }
        if (objects[number].argument & 2) {
            objects[number].position.x += slMulFX(slRandom(), (objects[number].work[3] << 16) * 2) - (objects[number].work[3] << 16);
            objects[number].position.y += slMulFX(slRandom(), (objects[number].work[4] << 16) * 2) - (objects[number].work[4] << 16);
            objects[number].position.z += slMulFX(slRandom(), (objects[number].work[5] << 16) * 2) - (objects[number].work[5] << 16);
            if (objects[number].argument & 4) {
                objects[number].speed.x += slMulFX(slRandom(), (objects[number].work[11] << 16) * 2) - (objects[number].work[11] << 16);
                objects[number].speed.y += slMulFX(slRandom(), (objects[number].work[12] << 16) * 2) - (objects[number].work[12] << 16);
                objects[number].speed.z += slMulFX(slRandom(), (objects[number].work[13] << 16) * 2) - (objects[number].work[13] << 16);
            }
        }
    } else {
        if (objects[number].argument & 1 && !objects[number].work[28]) {
            objects[number].position.x += objects[number].work[16] << 11;
            objects[number].position.y += objects[number].work[17] << 11;
            objects[number].position.z += objects[number].work[18] << 11;
            if (objects[number].argument & 4) {
                objects[number].speed.x += objects[number].work[20] << 11;
                objects[number].speed.y += objects[number].work[21] << 11;
                objects[number].speed.z += objects[number].work[22] << 11;
            }
        }
        if (objects[number].argument & 4) {
            vector.x = objects[number].position.x;
            vector.y = objects[number].position.y;
            vector.z = objects[number].position.z;
            objects[number].position.x = objects[number].speed.x;
            objects[number].position.y = objects[number].speed.y;
            objects[number].position.z = objects[number].speed.z;
            objects[number].speed.x = vector.x;
            objects[number].speed.y = vector.y;
            objects[number].speed.z = vector.z;
        }
        if (objects[number].argument & 8) {
            swap = objects[number].model;
            objects[number].model = objects[number].work[6];
            objects[number].work[6] = swap;
            swap = objects[number].frame;
            objects[number].frame = objects[number].work[7];
            objects[number].work[7] = swap;
            if (!objects[number].work[28]) {
                objects[number].flags &= ~0x80;
                objects[number].flags |= objects[number].work[29];
            } else
                objects[number].flags |= 0x80;
        }
        count = objects[number].work[25]--;
        if (!count) {
            if (objects[number].argument & 8 && !objects[number].work[28])
                objects[number].work[7]++;
            else
                objects[number].frame++;
            objects[number].work[25] = objects[number].work[26];
            objects[number].work[24]--;
            if (!objects[number].work[24])
                if ((s8)objects[number].argument < 0) {
                    objects[number].flags &= 0x7FFF;
                    objects[number].kind = 24;
                    objects[number].argument = objects[number].work[14];
                    objects[number].number |= 0x8000;
                } else
                    free_object(number);
        }
        objects[number].work[28] = ~objects[number].work[28];
    }
}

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

void obj_navigator(u8 number)
{
    s16 light = objects[number].after;

    if (objects[number].flags > 0) {
        if (!demo) {
            if (navigator == stage || navigators_cleared[stage]) {
                free_object_parts(number);
                return;
            }
            if (stage == 6 && navigators_cleared_count != 6) {
                free_object_parts(number);
                return;
            }
        } else if (navigator == stage) {
            free_object_parts(number);
            return;
        }
        objects[number].flags |= 0x8780;
        objects[number].hit_by |= 128;
        if (stage != 6)
            put_on_ground(number);
        objects[number].position.y -= 0x180000;
        objects[number].shape = 0;
        objects[number].radius = 16;
        objects[number].model = 649;
        objects[number].color = 0x39A0;
        objects[number].damage = 0;
        objects[number].life = 1;
        objects[light].flags |= 128;
        objects[light].position.x = 0;
        objects[light].position.y = -0x300000;
        objects[light].position.z = 0;
        objects[light].shape = 0;
        objects[light].radius = 48;
        objects[light].model = 659;
        objects[light].color = 0x39A0;
        objects[light].sprite_scale = 0x18000;
        objects[number].work[1] = 0;
        return;
    }
    if (check_far(&objects[number].position) < 0 || !objects[number].life)
        free_object_parts(number);
    objects[light].position.y = slMulFX(slSin(objects[number].work[1]), 0x40000) - 0x300000;
    objects[number].work[1] += 1024;
    if ((s8)objects[number].hit < 0) {
        talk_request = 1;
        objects[number].number = 0;
        free_object_parts(number);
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

void obj_debris(s8 number)
{
    Vector unused;

    if (objects[number].flags > 0) {
        objects[number].flags |= 0x8040;
        objects[number].shape = 0;
        objects[number].radius = 512;
        objects[number].turn_order = 7;
        objects[number].angle.y = slRandom();
        objects[number].angle.z = slRandom();
        if (!objects[number].argument) {
            objects[number].model = 22;
            objects[number].scale.x = 0;
            objects[number].work[31] = slRandom();
            if (objects[number].work[31] & 1)
                objects[number].work[2] = -1024;
            else
                objects[number].work[2] = 1024;
            if (objects[number].work[31] & 2)
                objects[number].work[3] = -1024;
            else
                objects[number].work[3] = 1024;
            objects[number].work[1] = 64;
        } else {
            objects[number].model = 23;
            angles_to_vector(objects[number].angle.y, objects[number].angle.z, 0x200000, &objects[number].speed);
            objects[number].work[1] = 8;
        }
    } else {
        if (!objects[number].argument) {
            if (objects[number].scale.x < 0x20000)
                objects[number].scale.x += 0x2000;
            if (objects[number].work[31] & 1)
                objects[number].work[2] += 16;
            else
                objects[number].work[2] -= 16;
            if (objects[number].work[31] & 2)
                objects[number].work[3] += 16;
            else
                objects[number].work[3] -= 16;
            objects[number].angle.y += objects[number].work[2];
            objects[number].angle.z += objects[number].work[3];
        } else {
            objects[number].position.x += objects[number].speed.x;
            objects[number].position.y += objects[number].speed.y;
            objects[number].position.z += objects[number].speed.z;
        }
        if (!objects[number].work[1]) {
            objects[number].scale.z -= 0x4000;
            if (objects[number].scale.z <= 0)
                free_object_parts(number);
        } else
            objects[number].work[1]--;
    }
}
