/* Common objects */
#include "stage.h"

extern Object objects[112];
extern s16 message_wanted, no_new_objects, stage, stage_ending;
extern s32 check_map(), explode_object(), clear_shots(), free_objects_from_kind(), kill_all_objects(), music_fade_out(), music_fade_to();
extern s32 new_object(), say_line(), start_color_fade(), stop_color_fade(), free_object(), check_far(), free_object_parts(), put_on_ground();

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
