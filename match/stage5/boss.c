/* Boss */
#include "stage.h"

typedef struct { u16 f0; } Of_strength;
extern s16 room;
extern Object objects[112];
extern u16 strength;
extern s32 text_locate(), put_picture(), fill_text(), slMulFX(), slDivFX(), angles_to_vector(), explode_object(), slRandom(), free_object_parts();
extern s32 slSin();
extern void boss5_first_form(), boss5_init(), boss5_second_form();

void put_characters(s32 which, s32 value2, s32 amount, u16 mode)
{
    s16 *p;
    s32 i, value, j;

    i = value2;
    do {
        p = which;
        value = mode;
        j = amount;
        do {
            *p = value;
            p++;
            value = (u16)(value + value2);
            j--;
        } while (j > 0);
        which += 128;
        mode++;
        i--;
    } while (i > 0);
}

void draw_floor_number(s32 floor)
{
    s16 pictures[6] = {813, 867, 894, 894, 921};
    s16 bars, i;
    u16 picture;
    u8 x;

    fill_text(text_locate(13, 8), 8, 16, 0);
    if (floor > 0) {
        bars = (floor >> 1) + 1;
        x = 13;
        if (bars > 5)
            bars = 5;
        for (i = 0; i < bars; i++) {
            picture = pictures[i] | 0x2000;
            put_characters(text_locate(x, 8), 3, 3, picture);
            x += 3;
        }
        if (floor > 15) {
            bars = (room << 1) + 0x6182;
            put_picture(text_locate(19, 12), 3, 2, bars);
        }
    }
}

void obj_boss_stage_5(s8 object)
{
    s16 value;

    if (objects[object].flags >= 0) {
        objects[object].work[31] = 0;
        boss5_init(object);
    } else {
        value = objects[object].work[31];
        switch (value) {
        case 0:
            boss5_first_form(object);
            if (objects[object].step < 0) {
                objects[object].work[31]++;
                boss5_init(object);
            }
            break;
        case 1:
            boss5_second_form(object);
            break;
        }
    }
}

s32 check_boss5_hall(Vector *position)
{
    s32 result;

    if ((u32)(position->x - 0x28200000) <= 0x3C00000)
        if ((u32)(position->z - 0x12200000) <= 0x3C00000)
            if ((u32)(position->y + 0x2000000) > 0x2000000)
                result = -1;
            else
                result = 0;
        else
            result = -1;
    else
        result = -1;
    return result;
}

void point_between(Vector *from, Vector *to, s32 amount, Vector *where_to)
{
    where_to->x = slMulFX(amount, to->x - from->x) + from->x;
    where_to->y = slMulFX(amount, to->y - from->y) + from->y;
    where_to->z = slMulFX(amount, to->z - from->z) + from->z;
}

void clip_to_boss5_hall(from, to, where_to)
    Vector *from;
    Vector *to;
    Vector *where_to;
{
    s32 quotient, quotient2, quotient3, quotient4, quotient5, quotient6;

    where_to->x = to->x;
    where_to->y = to->y;
    where_to->z = to->z;
    quotient = slDivFX(where_to->x - from->x, 0x28200000 - from->x);
    if ((u32)quotient <= 0x10000)
        point_between(from, where_to, quotient, where_to);
    quotient2 = slDivFX(where_to->x - from->x, 0x2BE00000 - from->x);
    if ((u32)quotient2 <= 0x10000)
        point_between(from, where_to, quotient2, where_to);
    quotient3 = slDivFX(where_to->z - from->z, 0x12200000 - from->z);
    if ((u32)quotient3 <= 0x10000)
        point_between(from, where_to, quotient3, where_to);
    quotient4 = slDivFX(where_to->z - from->z, 0x15E00000 - from->z);
    if ((u32)quotient4 <= 0x10000)
        point_between(from, where_to, quotient4, where_to);
    quotient5 = slDivFX(where_to->y - from->y, -from->y);
    if ((u32)quotient5 <= 0x10000)
        point_between(from, where_to, quotient5, where_to);
    quotient6 = slDivFX(where_to->y - from->y, -0x2000000 - from->y);
    if ((u32)quotient6 <= 0x10000)
        point_between(from, where_to, quotient6, where_to);
}

void obj_nothing_72(void)
{

}

void obj_boss5_needle(s8 object)
{
    Vector old;

    if (objects[object].flags > 0) {
        objects[object].flags |= -32640;
        objects[object].shape = 2;
        objects[object].radius = 64;
        objects[object].height = 2;
        objects[object].turn_order = 7;
        objects[object].model = 577;
        objects[object].color = 0x3900;
        objects[object].sprite_flags = 0;
        objects[object].sprite_scale = 0x40000;
        objects[object].damage = 64;
        objects[object].damage_type = 0;
        angles_to_vector(objects[object].angle.y, objects[object].angle.z, 0x800000, &objects[object].speed);
        objects[object].work[0] = 2;
    } else
        switch (objects[object].step) {
        case 0:
            objects[object].frame++;
            if (!(--objects[object].work[0])) {
                objects[object].flags &= -129;
                objects[object].hit_by |= 128;
                objects[object].model = 111;
                objects[object].frame = 0;
                objects[object].step++;
                objects[object].position.x += objects[object].speed.x;
                objects[object].position.y += objects[object].speed.y;
                objects[object].position.z += objects[object].speed.z;
            }
            break;
        case 1:
            objects[object].hit |= 1;
            if (objects[object].hit & 0x8080) {
                objects[object].argument = 0x2000;
                explode_object(object);
            } else {
                objects[object].work[16] = objects[object].position.x >> 16;
                objects[object].work[17] = objects[object].position.y >> 16;
                objects[object].work[18] = objects[object].position.z >> 16;
                objects[object].position.x += objects[object].speed.x;
                objects[object].position.y += objects[object].speed.y;
                objects[object].position.z += objects[object].speed.z;
                if (check_boss5_hall(&objects[object].position) < 0) {
                    old.x = objects[object].work[16] * 0x10000;
                    old.y = objects[object].work[17] * 0x10000;
                    old.z = objects[object].work[18] * 0x10000;
                    clip_to_boss5_hall(&old, &objects[object].position, &objects[object].matrix.place);
                    objects[object].argument = 0x3000;
                    explode_object(object);
                }
            }
            break;
        }
}

void obj_boss5_ball(s8 object)
{
    s32 hit;
    Vector next;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x7E80;
        objects[object].hit_by |= -0x7F80;
        objects[object].shape = 0;
        objects[object].radius = 16;
        objects[object].turn_order = 0;
        objects[object].model = 1536;
        objects[object].color = 0x3CB0;
        objects[object].sprite_flags = 0;
        objects[object].sprite_scale = 0x10000;
        if (strength < 0x8000)
            objects[object].life = 16;
        else
            objects[object].life = -1;
        objects[object].damage = 64;
        objects[object].damage_type = 0;
        angles_to_vector(slRandom(), objects[object].argument + (slRandom() & 0x7FFF), 0x180000, &objects[object].speed);
        objects[object].work[0] = 8;
    } else {
        if (!objects[object].work[0]) {
            objects[object].sprite_scale -= 0x2000;
            objects[object].radius = slMulFX(0x100000, objects[object].sprite_scale) >> 16;
            if (!objects[object].sprite_scale)
                free_object_parts(object);
        }
        next.x = objects[object].position.x + objects[object].speed.x;
        next.y = objects[object].position.y + objects[object].speed.y;
        next.z = objects[object].position.z + objects[object].speed.z;
        hit = 0;
        if (next.x < 0x28200000 || next.x > 0x2BE00000) {
            hit = 1;
            objects[object].speed.x = -objects[object].speed.x;
        }
        if (next.z < 0x12200000 || next.z > 0x15E00000) {
            hit = 1;
            objects[object].speed.z = -objects[object].speed.z;
        }
        if (next.y < -0x2000000 || next.y > 0) {
            hit = 1;
            objects[object].speed.y = -objects[object].speed.y;
        }
        if (hit && objects[object].work[0])
            objects[object].work[0]--;
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        objects[object].color ^= 192;
        if (!objects[object].life) {
            objects[object].argument = 0x2000;
            explode_object(object);
        }
    }
}

void obj_boss5_beam_splash(s8 object)
{
    if (objects[object].flags > 0) {
        objects[object].flags |= -0x8000;
        objects[object].shape = 0;
        objects[object].radius = 40;
        objects[object].turn_order = 13;
        objects[object].model = 106;
        objects[object].scale.x = 0x20000;
        objects[object].angle.x = slRandom();
        objects[object].work[0] = 2;
    } else {
        objects[object].scale.x += 0x8000;
        objects[object].scale.y += 0x2000;
        objects[object].scale.z = objects[object].scale.y;
        if (!(--objects[object].work[0]))
            free_object_parts(object);
        objects[object].angle.x += 0x4000;
    }
}

void boss5_ribbon_colors(at)
    s32 at;
{
    s16 *cells = (s16 *) 0x25C0E1C0;
    s16 colors[8] = {0x83E0, 0xA300, 0xC200, 0xE100, 0xFC00, 0xE100, 0xC200, 0xA300};
    s32 last = (at - 1) & 7;

    cells[0] = colors[at];
    cells[1] = colors[at];
    cells[2] = colors[last];
    cells[3] = colors[last];
}

void obj_boss5_light(s8 object)
{
    s8 part;
    s32 i;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x8000;
        objects[object].shape = 0;
        objects[object].radius = 512;
        objects[object].turn_order = 2;
        objects[object].model = 89;
        objects[object].scale.y = 0x20000;
        objects[object].scale.x = (objects[object].scale.z = 0);
        part = objects[object].after;
        i = 0;
        while (part >= 0) {
            objects[part].matrix_flags |= 128;
            objects[part].position.x = (objects[part].position.y = (objects[part].position.z = 0));
            objects[part].shape = 0;
            objects[part].radius = 512;
            objects[part].turn_order = 2;
            objects[part].model = 88;
            objects[part].scale.y = 0;
            objects[part].hidden = -1;
            objects[part].work[0] = i * 0x4000;
            objects[part].work[1] = i++ * 16;
            part = objects[part].after;
        }
        objects[object].work[0] = 32;
    } else {
        switch (objects[object].step) {
        case 0:
            if (objects[object].scale.x < 0x10000) {
                objects[object].scale.x += 0x1000;
                objects[object].scale.z = objects[object].scale.x;
            }
            if (!(--objects[object].work[0])) {
                objects[object].step++;
                objects[object].work[0] = 128;
                part = objects[object].after;
                while (part >= 0) {
                    objects[part].hidden = 0;
                    part = objects[part].after;
                }
            }
            break;
        case 1:
            part = objects[object].after;
            while (part >= 0) {
                objects[part].scale.x = slMulFX(slSin(objects[part].work[0]), 0x8000) + 0x10000;
                objects[part].scale.z = objects[part].scale.x;
                if (!objects[part].work[1]) {
                    if (objects[part].scale.y < 0x20000)
                        objects[part].scale.y += 0x1000;
                } else
                    objects[part].work[1]--;
                objects[part].work[0] += 512;
                part = objects[part].after;
            }
            if (!(--objects[object].work[0])) {
                objects[object].step++;
                objects[object].work[0] = 24;
            }
            break;
        case 2:
            if (objects[object].scale.x > 0) {
                objects[object].scale.x -= 0x1000;
                objects[object].scale.z = objects[object].scale.x;
            }
            part = objects[object].after;
            while (part >= 0) {
                if (objects[part].scale.x > 0) {
                    objects[part].scale.x -= 0x1000;
                    if (objects[part].scale.x < 0)
                        objects[part].scale.x = 0;
                    objects[part].scale.z = objects[part].scale.x;
                }
                if (objects[part].scale.y > 0)
                    objects[part].scale.y -= 2048;
                part = objects[part].after;
            }
            if (!(--objects[object].work[0]))
                free_object_parts(object);
            break;
        }
        objects[object].angle.y += 0x1000;
        object = objects[object].after;
        i = 3072;
        while (object >= 0) {
            objects[object].angle.y += i;
            object = objects[object].after;
            i = -i;
        }
    }
}
