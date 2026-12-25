/* Shots */
#include "stage.h"

typedef struct { u16 f0; } Of_strength;
typedef struct { s16 a[49]; Point target; s16 b[4]; } MissileShot;
extern s32 data_06094000[], shot_routines[];
extern Shot shots[64];
extern s16 data_0605A1FC[];
extern u8 debug_show_balls, view_matrix[], free_shot_count;
extern s8 free_shots[], data_060682A1[];
extern u16 paused;
extern Of_strength strength;
extern s32 rotate_matrix(), slCheckOnScreen(), slPopMatrix(), slPushMatrix(), slPutPolygonS(), slPutSprite(), slTranslate(), aim_at_player();
extern s32 angles_to_vector(), check_far(), check_map(), get_angles_to_player(), sound_play_at_2(), turn_angle(), slMulFX(), check_far_shot();
extern void slLoadMatrix(), slScale(), run_shot();

void draw_shots(void)
{
    s32 place[4];
    s16 attributes[6];
    s8 i;
    s32 model;

    slPushMatrix();
    for (i = 0; i <= 63; i++) {
        if (shots[i].flags & 1 && shots[i].flags < 0 && !shots[i].hidden) {
            slLoadMatrix(view_matrix);
            if ((u32)slCheckOnScreen(&shots[i].position, (s16)shots[i].radius * 0x20000) <= 0x7FFFFFF)
                if (debug_show_balls) {
                    slTranslate(shots[i].position.x, shots[i].position.y, shots[i].position.z);
                    slScale((s16)shots[i].radius * 0x10000, (s16)shots[i].radius * 0x10000, (s16)shots[i].radius * 0x10000);
                    model = data_06094000;
                    slPutPolygonS(*((s32 *)model));
                } else if ((s8)shots[i].flags < 0) {
                    place[0] = shots[i].position.x;
                    place[1] = shots[i].position.y;
                    place[2] = shots[i].position.z;
                    place[3] = shots[i].sprite_scale;
                    attributes[0] = shots[i].model + shots[i].frame;
                    attributes[1] = 0x1080;
                    attributes[2] = shots[i].color;
                    attributes[3] = 0;
                    attributes[4] = data_0605A1FC[((u16)shots[i].sprite_flags >> 8) & 15] | ((shots[i].sprite_flags & 3) << 4) | 2;
                    slPutSprite(place, attributes, shots[i].sprite_angle);
                } else {
                    slTranslate(shots[i].position.x, shots[i].position.y, shots[i].position.z);
                    rotate_matrix(shots[i].turn_order, &shots[i].angle);
                    slTranslate(shots[i].offset.x, shots[i].offset.y, shots[i].offset.z);
                    slScale(shots[i].scale.x, shots[i].scale.y, shots[i].scale.z);
                    model = shots[i].model;
                    model += shots[i].frame;
                    slPutPolygonS(data_06094000[model]);
                }
        }
    }
    slPopMatrix();
}

void init_shots(void)
{
    s8 i;

    for (i = 0; i <= 63; i++) {
        shots[i].flags = 0;
        shots[i].hit = 0;
        shots[i].hits = 0;
        shots[i].kind = 0;
        shots[i].radius = 0;
        shots[i].position.z = 0;
        shots[i].position.y = 0;
        shots[i].position.x = 0;
        shots[i].speed.z = 0;
        shots[i].speed.y = 0;
        shots[i].speed.x = 0;
        shots[i].offset.z = 0;
        shots[i].offset.y = 0;
        shots[i].offset.x = 0;
        shots[i].scale.z = 0x10000;
        shots[i].scale.y = 0x10000;
        shots[i].scale.x = 0x10000;
        shots[i].angle.x = (shots[i].angle.y = (shots[i].angle.z = 0));
        shots[i].turn_order = 0;
        shots[i].model = 0;
        shots[i].frame = 0;
        shots[i].color = 0;
        shots[i].sprite_flags = 0;
        shots[i].sprite_scale = 0x10000;
        shots[i].sprite_angle = 0;
        shots[i].damage = 0;
        shots[i].argument = 0;
        shots[i].age = 0;
        shots[i].hidden = 0;
        shots[i].damage_type = 0;
        shots[i].work[0] = 0;
        shots[i].work[1] = 0;
        shots[i].work[2] = 0;
        shots[i].work[3] = 0;
        shots[i].work[4] = 0;
        shots[i].work[5] = 0;
        shots[i].work[6] = 0;
        shots[i].work[7] = 0;
    }
    free_shot_count = 64;
    for (i = 0; i <= 63; i++)
        free_shots[i] = i;
}

s32 new_shot(u8 kind2, Vector *position2, s16 argument2, s16 yaw, s16 pitch)
{
    s8 shot, i;

    if (!free_shot_count)
        return -1;
    shot = free_shots[0];
    shots[shot].flags = 1;
    shots[shot].hit = 0;
    shots[shot].hits = 0;
    shots[shot].kind = kind2;
    shots[shot].radius = 0;
    shots[shot].position.x = position2->x;
    shots[shot].position.y = position2->y;
    shots[shot].position.z = position2->z;
    shots[shot].speed.z = 0;
    shots[shot].speed.y = 0;
    shots[shot].speed.x = 0;
    shots[shot].offset.z = 0;
    shots[shot].offset.y = 0;
    shots[shot].offset.x = 0;
    shots[shot].scale.z = 0x10000;
    shots[shot].scale.y = 0x10000;
    shots[shot].scale.x = 0x10000;
    shots[shot].angle.x = 0;
    shots[shot].angle.y = yaw;
    shots[shot].angle.z = pitch;
    shots[shot].turn_order = 0;
    shots[shot].frame = 0;
    shots[shot].color = 0;
    shots[shot].sprite_flags = 0;
    shots[shot].sprite_scale = 0x8280;
    shots[shot].sprite_angle = 0;
    shots[shot].step = 0;
    shots[shot].argument = argument2;
    shots[shot].age = 0;
    shots[shot].hidden = 0;
    shots[shot].damage_type = 0;
    shots[shot].work[0] = 0;
    shots[shot].work[1] = 0;
    shots[shot].work[2] = 0;
    shots[shot].work[3] = 0;
    shots[shot].work[4] = 0;
    shots[shot].work[5] = 0;
    shots[shot].work[6] = 0;
    shots[shot].work[7] = 0;
    free_shot_count--;
    if (free_shot_count)
        for (i = 0; i < free_shot_count; i++)
            free_shots[i] = data_060682A1[i];
    return shot;
}

void new_shots_fan(u8 kind, Vector *place, s16 argument, s16 yaw, s16 pitch, u16 count)
{
    s16 angle, i;

    angle = (count - 1) * 2048;
    angle = -angle / 2;
    for (i = 0; i < count; i++) {
        new_shot(kind, place, argument, (s16)(yaw + angle), pitch);
        angle += 2048;
    }
}

void shot_task(void)
{
    s32 i, j, value;

    if (!paused) {
        i = 0;
        for (j = 0; j <= 63; j++) {
            if (!(shots[j].flags & 1)) {
                free_shots[i] = j;
                i++;
            }
        }
        free_shot_count = i;
        for (i = 0; i <= 63; i++) {
            if (shots[i].flags & 1) {
                run_shot(shot_routines[shots[i].kind], i);
                shots[i].hit = 0;
                shots[i].age++;
            }
        }
        j = (value = -1);
        for (i = 63; i >= 0; i--) {
            if (shots[i].flags & 1 && shots[i].flags < 0) {
                if ((s8)shots[i].hits < 0) {
                    next_harmful_shot[i] = j;
                    j = i;
                }
                if ((s16)shots[i].hits < 0) {
                    next_target_shot[i] = value;
                    value = i;
                }
            }
        }
        next_harmful_shot[64] = j;
        next_target_shot[64] = value;
    }
}

void shot_bullet(u8 shot)
{
    s16 value[2][3] = {{8, 545, 272}, {8, 559, 272}};
    s16 index;

    if (shots[shot].flags > 0) {
        shots[shot].flags |= -32640;
        shots[shot].model = 574;
        shots[shot].color = 0x3900;
        shots[shot].sprite_flags = 0;
        shots[shot].turn_order = 0;
        shots[shot].damage = 128;
        shots[shot].step = 0;
        shots[shot].sprite_scale = 0x20000;
        index = shots[shot].argument & 255;
        if (!index)
            index = 20;
        index += strength.f0 >> 13;
        if (shots[shot].argument >= 0)
            aim_at_player(&shots[shot].position, index * 0x10000, &shots[shot].speed);
        else
            angles_to_vector(shots[shot].angle.y, shots[shot].angle.z, index * 0x10000, &shots[shot].speed);
    }
    if (check_far(&shots[shot].position) < 0 || shots[shot].hit & 49280 || check_map(&shots[shot].position))
        shots[shot].flags = 0;
    else
        switch (shots[shot].step) {
        case 0:
            if (++shots[shot].frame == 2) {
                shots[shot].hits |= 128;
                index = (shots[shot].argument & 3840) >> 8;
                shots[shot].radius = value[index][0];
                shots[shot].model = value[index][1];
                shots[shot].frame = 0;
                shots[shot].color = value[index][2];
                shots[shot].sprite_scale = 0x10000;
                shots[shot].step++;
            }
            break;
        case 1:
            shots[shot].position.x += shots[shot].speed.x;
            shots[shot].position.y += shots[shot].speed.y;
            shots[shot].position.z += shots[shot].speed.z;
            shots[shot].frame = (shots[shot].frame + 1) & 3;
            break;
        }
}

void shot_missile(u8 shot)
{
    Vector unused;

    if (shots[shot].flags > 0) {
        shots[shot].flags |= 0x8000;
        shots[shot].hits |= 0x8080;
        shots[shot].offset.x = -0x60000;
        shots[shot].model = 16;
        shots[shot].radius = 8;
        shots[shot].turn_order = 7;
        shots[shot].damage = 128;
        shots[shot].damage_type = 2;
        shots[shot].work[1] = shots[shot].argument & 255;
        if (!shots[shot].work[1])
            shots[shot].work[1] = 8;
        shots[shot].work[1] += strength.f0 >> 13;
        angles_to_vector(shots[shot].angle.y, shots[shot].angle.z, shots[shot].work[1] * 0x10000, &shots[shot].speed);
        shots[shot].work[0] = 64;
        shots[shot].work[2] = 0;
        shots[shot].work[3] = 0;
        shots[shot].work[4] = (strength.f0 >> 8) + 512;
        shots[shot].work[7] = shots[shot].argument >> 8;
        sound_play_at_2(22, &shots[shot].position);
    }
    if (shots[shot].position.y > 0 || shots[shot].hit & 0x4080 || check_map(&shots[shot].position)) {
        shots[shot].flags &= 0x7FFF;
        shots[shot].kind = 4;
        shots[shot].argument = 4;
    } else if (check_far(&shots[shot].position) < 0)
        shots[shot].flags = 0;
    else {
        if (shots[shot].step <= 1 && shots[shot].hit) {
            shots[shot].flags |= 128;
            shots[shot].hits &= 0x7F7F;
            shots[shot].speed.x = (shots[shot].speed.y = (shots[shot].speed.z = 0));
            shots[shot].model = 528;
            shots[shot].sprite_flags = 0;
            shots[shot].color = 256;
            shots[shot].sprite_scale = 0x18000;
            shots[shot].step = 2;
            shots[shot].work[0] = 8;
            shots[shot].age = 0;
        }
        switch (shots[shot].step) {
        case 0:
            if (shots[shot].work[7]) {
                if ((s8)shots[shot].work[7] > 0)
                    shots[shot].work[7]--;
            } else {
                shots[shot].step++;
                shots[shot].age = -1;
            }
            break;
        case 1:
            if (!(shots[shot].age & 3))
                get_angles_to_player(&shots[shot].position, &((MissileShot *)shots)[shot].target);
            shots[shot].angle.y = turn_angle(shots[shot].angle.y, shots[shot].work[2], shots[shot].work[4]);
            shots[shot].angle.z = turn_angle(shots[shot].angle.z, shots[shot].work[3], shots[shot].work[4]);
            angles_to_vector(shots[shot].angle.y, shots[shot].angle.z, shots[shot].work[1] * 0x10000, &shots[shot].speed);
            if (!(--shots[shot].work[0]))
                shots[shot].step = -1;
            break;
        case 2:
            if (!(shots[shot].age & 1)) {
                shots[shot].frame++;
                if (!(--shots[shot].work[0]))
                    shots[shot].flags = 0;
            }
            break;
        }
        shots[shot].position.x += shots[shot].speed.x;
        shots[shot].position.y += shots[shot].speed.y;
        shots[shot].position.z += shots[shot].speed.z;
    }
}

void shot_bomb(u8 shot)
{
    Vector unused;
    s32 y2;

    if (shots[shot].flags > 0) {
        shots[shot].flags |= -0x8000;
        shots[shot].hits |= 128;
        shots[shot].model = 17;
        shots[shot].radius = 16;
        shots[shot].turn_order = 7;
        shots[shot].damage = 256;
        shots[shot].damage_type = 2;
        sound_play_at_2(31, &shots[shot].position);
    }
    if (shots[shot].hit & 49280 || shots[shot].position.y >= 0 || check_map(&shots[shot].position)) {
        shots[shot].flags &= 0x7FFF;
        shots[shot].kind = 4;
    } else {
        shots[shot].position.y += shots[shot].speed.y;
        y2 = shots[shot].speed.y;
        if (y2 <= 0x7FFFF)
            shots[shot].speed.y = y2 + 0x4000;
        if (shots[shot].angle.z > -0x4000)
            shots[shot].angle.z -= 1024;
    }
}

void shot_spinning(u8 shot)
{
    s32 argument2;

    if (shots[shot].flags > 0) {
        shots[shot].flags |= -32640;
        shots[shot].radius = 8;
        shots[shot].model = 574;
        shots[shot].color = 0x3900;
        shots[shot].sprite_flags = 0;
        shots[shot].turn_order = 0;
        shots[shot].damage = 128;
        shots[shot].step = 0;
        shots[shot].sprite_scale = 0x20000;
        argument2 = shots[shot].argument & 255;
        if (!argument2)
            argument2 = 20;
        argument2 = (s16)((strength.f0 >> 13) + argument2);
        if (shots[shot].argument >= 0)
            aim_at_player(&shots[shot].position, argument2 << 16, &shots[shot].speed);
        else
            angles_to_vector(shots[shot].angle.y, shots[shot].angle.z, argument2 << 16, &shots[shot].speed);
    }
    if (check_far(&shots[shot].position) < 0 || check_map(&shots[shot].position))
        shots[shot].flags = 0;
    else
        switch (shots[shot].step) {
        case 0:
            if (++shots[shot].frame == 2) {
                shots[shot].hits |= -32640;
                shots[shot].model = 549;
                shots[shot].frame = 0;
                shots[shot].color = 320;
                shots[shot].sprite_scale = 0x10000;
                shots[shot].step++;
            }
            break;
        case 1:
            if (shots[shot].hit & 49280) {
                shots[shot].hits &= 0x3F7F;
                shots[shot].step++;
            }
            shots[shot].position.x += shots[shot].speed.x;
            shots[shot].position.y += shots[shot].speed.y;
            shots[shot].position.z += shots[shot].speed.z;
            shots[shot].sprite_angle += 0x1000;
            break;
        case 2:
            if (!(shots[shot].age & 1) && ++shots[shot].frame == 4)
                shots[shot].flags = 0;
            break;
        }
}

void shot_blast(u8 shot)
{
    s16 step2;
    s32 x2;

    if (shots[shot].flags > 0) {
        shots[shot].flags &= -129;
        shots[shot].flags |= -0x8000;
        shots[shot].hits = (shots[shot].hits & 0x3FFF) | 128;
        shots[shot].model = 19;
        shots[shot].frame = 0;
        shots[shot].turn_order = 2;
        shots[shot].damage = 256;
        shots[shot].damage_type = 5;
        shots[shot].step = 0;
        shots[shot].age = 0;
        if (!shots[shot].argument)
            shots[shot].argument = 6;
        shots[shot].argument += strength.f0 >> 14;
        if (shots[shot].position.y >= 0) {
            shots[shot].position.y = 0;
            shots[shot].frame = 1;
        }
        sound_play_at_2(28, &shots[shot].position);
    }
    step2 = shots[shot].step;
    switch (step2) {
    case 0:
        shots[shot].scale.x += 0x20000;
        if (shots[shot].scale.x >= shots[shot].argument * 0x10000) {
            shots[shot].step++;
            shots[shot].work[0] = 8;
        }
        break;
    case 1:
        shots[shot].scale.x ^= 0x8000;
        if (!(--shots[shot].work[0]))
            shots[shot].step++;
        break;
    case 2:
        shots[shot].scale.x -= 0x10000;
        if (shots[shot].scale.x < 0)
            shots[shot].flags = 0;
        else {
            x2 = shots[shot].scale.x;
            shots[shot].scale.z = x2;
            shots[shot].scale.y = x2;
            shots[shot].radius = slMulFX(shots[shot].scale.x, 0x100000) >> 16;
            shots[shot].angle.y += 3072;
        }
        return;
    }
    x2 = shots[shot].scale.x;
    shots[shot].scale.z = x2;
    shots[shot].scale.y = x2;
    shots[shot].radius = slMulFX(shots[shot].scale.x, 0x100000) >> 16;
    shots[shot].angle.y += 3072;
}

void shot_fast(u8 shot)
{
    s32 argument2;

    if (shots[shot].flags > 0) {
        shots[shot].flags |= -0x8000;
        shots[shot].hits |= 128;
        shots[shot].radius = 8;
        shots[shot].model = 18;
        shots[shot].turn_order = 7;
        shots[shot].damage = 384;
        shots[shot].damage_type = 1;
        argument2 = shots[shot].argument & 255;
        if (!argument2)
            argument2 = 20;
        argument2 = (s16)((strength.f0 >> 13) + argument2);
        if (shots[shot].argument >= 0)
            get_angles_to_player(&shots[shot].position, &shots[shot].angle.y);
        angles_to_vector(shots[shot].angle.y, shots[shot].angle.z, argument2 << 16, &shots[shot].speed);
        sound_play_at_2(20, &shots[shot].position);
    }
    if (shots[shot].hit & 49280 || check_map(&shots[shot].position) || check_far_shot(&shots[shot].position) < 0)
        shots[shot].flags = 0;
    shots[shot].position.x += shots[shot].speed.x;
    shots[shot].position.y += shots[shot].speed.y;
    shots[shot].position.z += shots[shot].speed.z;
}
