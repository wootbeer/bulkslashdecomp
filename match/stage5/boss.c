/* Boss */
#include "stage.h"

typedef struct { s16 parent, model; s16 x, y, z; s16 turn_order; ANGLE angle_x, angle_y, angle_z; s16 middle_x, middle_y, middle_z; s16 shape, radius, height; } BossPart;
extern s16 room, sound_map_change[], section_loading, second_battle, no_disc;
extern Object objects[112];
extern u16 camera, strength;
extern Target targets[16];
extern Camera cameras[4];
extern s32 text_locate(), put_picture(), fill_text(), slMulFX(), stop_stage_fades(), start_color_fade(), sound_change_map_start();
extern s32 sound_change_map_end(), slRandom(), section_load_later(), new_object(), music_play_after(), slDivFX(), angles_to_vector();
extern s32 explode_object(), free_object_parts(), slSin();
extern void boss5_first_form(), boss5_second_form();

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

void boss5_pose(object)
    s8 object;
{
    s16 poses[4][18][3] = {{{925, -3183, 4708}, {0, 0, -9762}, {-4921, -530, -11102}, {20663, -4116, 17154}, {0, 0, -23832}, {3948, 891, -4842}, {24900, -2547, 19011}, {0, 0, -0x6000}, {0, 0, -4551}, {-7867, 2547, 13756}, {0, 0, -0x6000}, {0, 0, -4551}, {-12194, 4098, 15639}, {0, 0, -23864}, {3868, 873, -4829}, {-32172, 3378, 28554}, {0, 0, -9446}, {-4947, -529, -11246}}, {{0xA20, -3364, 8506}, {0, 0, -16339}, {-4009, -575, -8009}, {17322, -373, 16483}, {0, 0, -24755}, {937, -65, -7631}, {27079, -3223, 20269}, {0, 0, -22795}, {1613, 312, -5313}, {-6473, 1126, 14677}, {0, 0, -22955}, {1634, -85, -7772}, {-15239, 3913, 16232}, {0, 0, -24481}, {1064, 267, -4379}, {-27098, 0x5A0, 18959}, {0, 0, -21965}, {-2361, 126, -8102}}, {{7867, -2547, 13756}, {0, 0, -0x6000}, {0, 0, -4551}, {12104, -4116, 15613}, {0, 0, -23832}, {-3948, -891, -4842}, {32194, -3375, 28253}, {0, 0, -9555}, {4938, 529, -11197}, {-870, 3176, 4551}, {0, 0, -9493}, {4943, 529, -11225}, {-20753, 4134, 17180}, {0, 0, -23800}, {-4027, -908, -4855}, {-24973, 2565, 19043}, {0, 0, -24518}, {-64, -14, -4574}}, {{6151, -1311, 14302}, {0, 0, -22521}, {-1918, 84, -7791}, {16500, -3935, 16399}, {0, 0, -24521}, {108, 27, -4310}, {26731, -1321, 18557}, {0, 0, -22450}, {2029, -100, -7898}, {-3484, 3377, 9903}, {0, 0, -18663}, {3414, 558, -6919}, {-16645, 347, 16411}, {0, 0, -24789}, {-260, 18, -7630}, {-0x6C70, 3939, 21560}, {0, 0, -22190}, {-1927, -524, -4773}}};
    s32 boss, i;
    FIXED ratio;

    boss = object;
    object = objects[object].after;
    object = objects[object].after;
    object = objects[object].after;
    ratio = objects[boss].work[18] * 0x2000;
    i = 0;
    while (object >= 0) {
        objects[object].angle.x = poses[objects[boss].work[16]][i][0] + (slMulFX(ratio, poses[objects[boss].work[17]][i][0] - poses[objects[boss].work[16]][i][0] << 16) >> 16);
        objects[object].angle.y = poses[objects[boss].work[16]][i][1] + (slMulFX(ratio, poses[objects[boss].work[17]][i][1] - poses[objects[boss].work[16]][i][1] << 16) >> 16);
        objects[object].angle.z = poses[objects[boss].work[16]][i][2] + (slMulFX(ratio, poses[objects[boss].work[17]][i][2] - poses[objects[boss].work[16]][i][2] << 16) >> 16);
        i++;
        object = objects[object].after;
    }
}

void boss5_init(s8 object)
{
    BossPart first_parts[10] = {{0, 96, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 48, 0}, {0, 102, 49, 56, 0, 6, 0, 0x4000, 0, 0, 32, 0, 1, 32, 48}, {0, 102, 0, 56, 48, 6, 0, -0x8000, 0, 0, 32, 0, 1, 32, 48}, {0, 102, -49, 56, 0, 6, 0, -0x4000, 0, 0, 32, 0, 1, 32, 48}, {0, 102, 0, 56, -48, 6, 0, 0, 0, 0, 32, 0, 1, 32, 48}, {0, 103, 0, 118, 0, 0, 0, -0x4000, 0, 0, 0, 0, -1, 32, 0}, {0, 104, 40, 110, 0, 15, 0, 0, 25486, 0, 0, 0, -1, 32, 0}, {0, 104, 0, 110, 40, 15, 0x4000, -7281, 0x4000, 0, 0, 0, -1, 32, 0}, {0, 104, -40, 110, 0, 15, 0, -0x8000, -25486, 0, 0, 0, -1, 32, 0}, {0, 104, 0, 110, -40, 15, 0x4000, 25486, -0x4000, 0, 0, 0, -1, 32, 0}};
    BossPart second_parts[21] = {{0, 96, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 32, 0}, {0, 100, 37, 25, 19, 3, 0, 0, 0, -12, 0, 0, -1, 16, 0}, {0, 101, 37, 25, -19, 3, 0, 0, 0, -12, 0, 0, -1, 16, 0}, {0, 97, 61, 19, -20, 15, 0, -0x4000, 0, -40, 0, 0, 2, 40, 8}, {3, 98, 104, -5, 0, 15, 0, 0, 0, -64, 0, 0, 2, 72, 12}, {4, 99, 90, 2, 0, 15, 0, 0, 0, -32, 0, 0, 0, 16, 0}, {0, 97, 38, 19, -19, 15, 0, -0x4000, 0, -40, 0, 0, 2, 40, 8}, {6, 98, 104, -5, 0, 15, 0, 0, 0, -64, 0, 0, 2, 72, 12}, {7, 99, 90, 2, 0, 15, 0, 0, 0, -32, 0, 0, 0, 16, 0}, {0, 97, 16, 19, -20, 15, 0, -0x4000, 0, -40, 0, 0, 2, 40, 8}, {9, 98, 104, -5, 0, 15, 0, 0, 0, -64, 0, 0, 2, 72, 12}, {10, 99, 90, 2, 0, 15, 0, 0, 0, -32, 0, 0, 0, 16, 0}, {0, 97, 62, 19, 21, 15, 0, 0x4000, 0, -40, 0, 0, 2, 40, 8}, {12, 98, 104, -5, 0, 15, 0, 0, 0, -64, 0, 0, 2, 72, 12}, {13, 99, 90, 2, 0, 15, 0, 0, 0, -32, 0, 0, 0, 16, 0}, {0, 97, 37, 19, 21, 15, 0, 0x4000, 0, -40, 0, 0, 2, 40, 8}, {15, 98, 104, -5, 0, 15, 0, 0, 0, -64, 0, 0, 2, 72, 12}, {16, 99, 90, 2, 0, 15, 0, 0, 0, -32, 0, 0, 0, 16, 0}, {0, 97, 17, 19, 21, 15, 0, 0x4000, 0, -40, 0, 0, 2, 40, 8}, {18, 98, 104, -5, 0, 15, 0, 0, 0, -64, 0, 0, 2, 72, 12}, {19, 99, 90, 2, 0, 15, 0, 0, 0, -32, 0, 0, 0, 16, 0}};
    s8 i, part;

    if (!objects[object].work[31]) {
        if (!no_disc) {
            if (!objects[object].work[0]) {
                second_battle = 1;
                if (!section_load_later(7))
                    objects[object].work[0] = 1;
                return;
            }
            if (section_loading)
                return;
            if (sound_map_change[0] < 0)
                return;
            switch (objects[object].work[0]) {
            case 1:
                sound_change_map_start(8, 0);
                objects[object].work[0]++;
                return;
            case 2:
                if (!section_load_later(8))
                    objects[object].work[0]++;
                return;
            case 3:
                sound_change_map_end();
                music_play_after(0);
                break;
            }
        }
        stop_stage_fades();
        start_color_fade(1, 0xD00, 0x1400, 256, 0, 0);
        objects[object].flags |= -0x7EA0;
        part = object;
        for (i = 0; i < 10; i++) {
            objects[part].flags |= 64;
            if (first_parts[i].shape >= 0) {
                objects[part].shape = first_parts[i].shape;
                objects[part].radius = first_parts[i].radius;
                objects[part].height = first_parts[i].height;
                objects[part].life = -1;
            } else {
                objects[part].shape = 0;
                objects[part].radius = first_parts[i].radius;
                objects[part].height = first_parts[i].height;
                objects[part].life = 0;
            }
            objects[part].middle.x = first_parts[i].middle_x;
            objects[part].middle.y = first_parts[i].middle_y;
            objects[part].middle.z = first_parts[i].middle_z;
            if (i) {
                objects[part].position.x = first_parts[i].x << 16;
                objects[part].position.y = first_parts[i].y << 16;
                objects[part].position.z = first_parts[i].z << 16;
            }
            objects[part].angle.x = first_parts[i].angle_x;
            objects[part].angle.y = first_parts[i].angle_y;
            objects[part].angle.z = first_parts[i].angle_z;
            objects[part].model = first_parts[i].model;
            objects[part].hidden = -1;
            objects[part].turn_order = first_parts[i].turn_order;
            objects[part].parent = first_parts[i].parent;
            objects[part].damage = 256;
            part = objects[part].after;
        }
        while (part >= 0) {
            objects[part].hidden = -1;
            part = objects[part].after;
        }
        objects[object].work[0] = 0;
        objects[object].work[1] = 128;
        objects[object].work[4] = slRandom();
        objects[object].work[5] = 512;
        objects[object].work[6] = 0;
        objects[object].work[8] = 0;
        objects[object].work[9] = 0x1000;
        objects[object].work[10] = 0;
        objects[object].work[11] = 64;
        objects[object].points = 4000;
        objects[object].life = 1024;
        new_object(66, &objects[object].position, 0, 1);
        objects[object].position.y = -0x880000;
        camera = 2;
        cameras[2].position.x = objects[object].position.x;
        cameras[2].position.y = objects[object].position.y;
        cameras[2].position.z = objects[object].position.z;
        cameras[2].yaw = 0x2000;
        cameras[2].roll = -0x2000;
        cameras[2].distance = 0x2000000;
        cameras[2].height = 0;
        start_color_fade(4, 0xD2E, 0x142E, 1, 0, 12);
        start_color_fade(4, 0xD3E, 0x143E, 1, 0, 8);
        start_color_fade(4, 0xD4E, 0x144E, 1, 0, 12);
        start_color_fade(4, 0xD5E, 0x145E, 1, 0, 8);
        start_color_fade(4, 0xD6E, 0x146E, 1, 0, 12);
        for (part = 0; part < 16; part++)
            targets[part].on = 0;
    } else {
        objects[object].flags |= -0x7EA0;
        i = 0;
        part = object;
        while (part >= 0) {
            objects[part].flags |= 64;
            if (second_parts[i].shape >= 0) {
                objects[part].shape = second_parts[i].shape;
                objects[part].radius = second_parts[i].radius;
                objects[part].height = second_parts[i].height;
                objects[part].life = -1;
            } else {
                objects[part].shape = 0;
                objects[part].radius = second_parts[i].radius;
                objects[part].height = second_parts[i].height;
                objects[part].life = 0;
            }
            objects[part].middle.x = second_parts[i].middle_x;
            objects[part].middle.y = second_parts[i].middle_y;
            objects[part].middle.z = second_parts[i].middle_z;
            objects[part].work[30] = objects[part].middle.x;
            objects[part].middle.x = 0;
            if (i) {
                objects[part].speed.x = second_parts[i].x << 16;
                objects[part].speed.y = second_parts[i].y << 16;
                objects[part].speed.z = second_parts[i].z << 16;
                objects[part].position.x = (objects[part].position.y = (objects[part].position.z = 0));
                objects[part].angle.x = second_parts[i].angle_x;
                objects[part].angle.y = second_parts[i].angle_y;
                objects[part].angle.z = second_parts[i].angle_z;
            } else
                objects[part].speed.x = (objects[part].speed.y = (objects[part].speed.z = 0));
            objects[part].model = second_parts[i].model;
            objects[part].hidden = -1;
            objects[part].turn_order = second_parts[i].turn_order;
            objects[part].parent = second_parts[i].parent;
            objects[part].damage = 256;
            i++;
            part = objects[part].after;
        }
        objects[object].work[0] = 0;
        objects[object].work[1] = 64;
        objects[object].work[6] = 0;
        objects[object].work[8] = 0;
        objects[object].work[9] = (slRandom() & 31) + 32;
        objects[object].work[16] = 1;
        objects[object].work[17] = 2;
        objects[object].work[18] = 0;
        objects[object].work[19] = 1;
        objects[object].work[20] = 2;
        objects[object].work[24] = 0;
        objects[object].points = 6000;
        objects[object].life = 2048;
        objects[object].hidden = 0;
        objects[object].step = 1;
        boss5_pose(object);
        objects[object].step = 0;
        camera = 2;
        cameras[2].position.x = objects[object].position.x;
        cameras[2].position.y = objects[object].position.y;
        cameras[2].position.z = objects[object].position.z;
        cameras[2].yaw = objects[object].angle.y + 0x6000;
        cameras[2].roll = -0x1000;
        cameras[2].distance = 0x1000000;
        cameras[2].height = 0;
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
