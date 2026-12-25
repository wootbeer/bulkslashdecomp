/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct { u8 pad0[1]; s8 f1; s16 f2; s16 f4; s16 f6; u8 pad1[1]; s8 f9; s16 f10; s16 f12; s16 f14; s16 f16; } Of_giant_parts;
typedef struct { u8 f0[32]; } Of_giant_routes;
extern u8 giant_foot_places[];
extern void memcpy();
typedef struct {
    s16 flags, hit, matrix_flags, hit_by;
    u16 kind;
    s16 number;
    u8 damage_type, shape;
    u16 radius, height;
    s16 step;
    FIXED position[3], speed[3], offset[3], hit_from[3], scale[3];
    s16 middle[3];
    u16 turn_order;
    ANGLE angle[3];
    u8 parts, root;
    s8 before, after;
    u8 index, parent;
    s16 hidden;
    u16 model, frame;
    s16 sprite_flags;
    u16 color;
    ANGLE sprite_angle;
    FIXED sprite_scale;
    s16 life;
    u16 points, age, unknown_7A;
    s16 argument;
    u16 damage;
    Matrix matrix;
    s16 turning[2];
    Point gun_aim;
    s16 work_5[3];
    Point aim;
    s16 work_11[21];
} GiantObject;
typedef struct {
    s16 parent, matrix_flags, life, turn_order;
    s16 shape, radius, height;
    s16 model, points;
} GiantPart;
extern GiantPart giant_parts[];
extern Object objects[];
extern Target targets[16];
extern u8 giant_routes[][32];
extern s8 giant_states[];
extern s8 object_destroyed[];
extern s16 targets_left;
extern s16 message_wanted;
extern s32 new_effect();
extern s32 new_object();
extern s32 slRandom();
extern s32 slMulFX();
extern s32 slSin();
extern s32 rotate_matrix();
extern s32 slPushUnitMatrix();
extern s32 slPopMatrix();
extern s32 slCalcPoint();
extern s32 turn_angle();
extern s32 get_angles_to_player();
extern s32 remove_object_parts();
extern s32 free_object_parts();
extern s32 explode_object();
extern s32 scatter_object();
extern s32 sound_play_at_2();
extern s32 giant_check_part();
extern s32 flat_distance_to_player();
extern s32 giant_place_foot();
extern s32 giant_aim_foot();
extern s32 giant_move_foot();
extern s32 giant_join_leg();
extern s32 giant_gun_task();
extern s32 music_fade_to();
extern s32 say_line();
extern void slLoadTranslate();
extern void slTranslate();
extern void slRotY();
extern void add_to_vector();
extern void set_parts_argument();
extern void giant_snap_to_start();
extern FIXED slDivFX();
#define PLACE_ABOVE(to, from, distance) \
    do { \
        to.x = from.x; \
        to.y = from.y; \
        to.y -= distance; \
        to.z = from.z; \
    } while (0)
void obj_giant(u8 object)
{
    s16 places[16][3] = {
        { 0, 0, 0 },
        { 120, 136, -120 }, { 120, 136, 120 }, { -120, 136, -120 }, { -120, 136, 120 },
        { 56, 48, -40 }, { 56, 48, 40 }, { -56, 48, -40 }, { -56, 48, 40 },
        { 0, -104, 0 }, { 0, -80, 0 }, { 0, -128, 0 }, { 56, 0, 0 },
        { 0, 64, 0 }, { 0, 0, -114 }, { 0, 0, 114 }
    };
    ANGLE guns[3][3] = { { 0x4000, 0x4000, 0 }, { 0, -0x4000, 0 }, { 0, 0x4000, 0 } };
    s16 feet[8][3] = { { 192, 0, -120 }, { 192, 0, 120 }, { -64, 0, -120 }, { -64, 0, 120 }, { 120, 0, -120 }, { 120, 0, 120 }, { -120, 0, -120 }, { -120, 0, 120 } };
    Vector place;
    s16 part, i, angle;
    s16 *foot;
    FIXED height, low;

    if (object_destroyed[128]) {
        part = new_effect(13, &objects[object].position, 0, -1);
        if (part >= 0)
            object_destroyed[128] = 0;
    }
    if (objects[object].flags >= 0) {
        objects[object].flags |= -0x8000;
        part = object;
        for (i = 0; i < objects[object].parts; i++) {
            objects[part].flags |= 64;
            objects[part].parent = giant_parts[i].parent;
            objects[part].matrix_flags |= giant_parts[i].matrix_flags;
            objects[part].life = giant_parts[i].life;
            objects[part].turn_order = giant_parts[i].turn_order;
            objects[part].shape = giant_parts[i].shape;
            objects[part].radius = giant_parts[i].radius;
            objects[part].height = giant_parts[i].height;
            objects[part].model = giant_parts[i].model;
            objects[part].points = giant_parts[i].points;
            if (objects[part].life)
                objects[part].hit_by |= -0x7F80;
            if (i)
                (objects[object].work + i)[7] = part;
            if (i < 5) {
                objects[part].position.x += places[i][0] << 16;
                objects[part].position.y += places[i][1] << 16;
                objects[part].position.z += places[i][2] << 16;
            } else {
                objects[part].position.x = places[i][0] << 16;
                objects[part].position.y = places[i][1] << 16;
                objects[part].position.z = places[i][2] << 16;
            }
            if (i) {
                objects[part].work[16] = places[i][0];
                objects[part].work[17] = places[i][1];
                objects[part].work[18] = places[i][2];
                objects[part].age = i;
            }
            if (i > 12) {
                angle = i - 13;
                objects[part].angle.x = guns[angle][0];
                objects[part].work[6] = guns[angle][1];
                objects[part].work[7] = guns[angle][2];
            }
            objects[part].scale.x = objects[part].scale.y = objects[part].scale.z = 0x14000;
            part = objects[part].after;
        }
        slPushUnitMatrix();
        slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
        rotate_matrix(objects[object].turn_order, &objects[object].angle);
        part = objects[object].work[8];
        giant_place_foot(part, feet[0]);
        height = objects[part].position.y;
        part = objects[object].work[9];
        giant_place_foot(part, feet[1]);
        height += objects[part].position.y;
        part = objects[object].work[10];
        giant_place_foot(part, feet[2]);
        height += objects[part].position.y;
        part = objects[object].work[11];
        giant_place_foot(part, feet[3]);
        height += objects[part].position.y;
        objects[object].position.y = height / 4 - 0x880000;
        slPopMatrix();
        part = objects[object].work[16];
        objects[part].flags |= 352;
        part = objects[object].work[18];
        objects[part].flags &= -97;
        objects[part].flags |= 128;
        objects[part].color = 14720;
        objects[part].sprite_scale = 0x40000;
        objects[object].offset.y = 0x280000;
        objects[object].age = 1;
        objects[object].work[4] = 0;
        objects[object].work[31] = 0;
        part = objects[object].work[16];
        objects[part].work[31] = -1;
        object_destroyed[128] = 0;
        if (objects[object].argument < 0) {
            objects[object].argument = -objects[object].argument;
            objects[object].work[1] = 1;
        }
    }
    if (!objects[object].work[6]) {
        if (objects[object].work[1]) {
            objects[object].work[1] = 0;
            part = giant_routes[objects[object].argument][objects[object].work[0]];
            if (!part) {
                objects[object].work[0] = 0;
                part = giant_routes[objects[object].argument][objects[object].work[0]];
                giant_snap_to_start(objects[object].argument, &objects[object].position);
            }
            objects[object].work[0]++;
            objects[object].step = part >> 4 & 15;
            objects[object].age = 1;
            objects[object].unknown_7A = 0;
            objects[object].work[2] = part & 15;
        }
        switch (objects[object].step) {
        case 0:
            if (!objects[object].unknown_7A) {
                objects[object].unknown_7A++;
                objects[object].speed.x = 0x40000;
            }
            if ((objects[object].age & 31) == 5) {
                slPushUnitMatrix();
                slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                rotate_matrix(objects[object].turn_order, &objects[object].angle);
                slTranslate(0x800000, 0, 0);
                if (objects[object].work[4]) {
                    part = objects[object].work[8];
                    giant_aim_foot(part, feet[0]);
                    objects[part].work[0] = 28;
                    objects[part].work[1] = 1;
                    part = objects[object].work[11];
                    giant_aim_foot(part, feet[3]);
                    objects[part].work[0] = 28;
                    objects[part].work[1] = 1;
                } else {
                    part = objects[object].work[9];
                    giant_aim_foot(part, feet[1]);
                    objects[part].work[0] = 28;
                    objects[part].work[1] = 1;
                    part = objects[object].work[10];
                    giant_aim_foot(part, feet[2]);
                    objects[part].work[0] = 28;
                    objects[part].work[1] = 1;
                }
                slPopMatrix();
            }
            if (!(objects[object].age & 31)) {
                sound_play_at_2(23, &objects[object].position);
                objects[object].work[4] = (objects[object].work[4] + 1) & 1;
                if (--objects[object].work[2] <= 0)
                    objects[object].work[1] = 1;
                else if (!objects[object].work[7] && slRandom() < 0x3000)
                    objects[object].work[6] = 1;
            }
            break;
        case 1:
            if (!objects[object].unknown_7A) {
                part = objects[object].work[2];
                if (part < 8)
                    objects[object].unknown_7A = 256;
                else {
                    objects[object].unknown_7A = -256;
                    objects[object].work[2] = (16 - part) & 15;
                }
                objects[object].speed.x = 0;
            }
            if ((objects[object].age & 15) == 3) {
                slPushUnitMatrix();
                slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                rotate_matrix(objects[object].turn_order, &objects[object].angle);
                slRotY((ANGLE)(-objects[object].unknown_7A * 16));
                if (objects[object].work[4]) {
                    part = objects[object].work[8];
                    giant_aim_foot(part, feet[0]);
                    objects[part].work[0] = 14;
                    objects[part].work[1] = 1;
                    part = objects[object].work[11];
                    giant_aim_foot(part, feet[3]);
                    objects[part].work[0] = 14;
                    objects[part].work[1] = 1;
                } else {
                    part = objects[object].work[9];
                    giant_aim_foot(part, feet[1]);
                    objects[part].work[0] = 14;
                    objects[part].work[1] = 1;
                    part = objects[object].work[10];
                    giant_aim_foot(part, feet[2]);
                    objects[part].work[0] = 14;
                    objects[part].work[1] = 1;
                }
                slPopMatrix();
            }
            objects[object].angle.y += objects[object].unknown_7A;
            if (!(objects[object].age & 15)) {
                objects[object].work[4] = (objects[object].work[4] + 1) & 1;
                sound_play_at_2(23, &objects[object].position);
            }
            if (!(objects[object].age & 31)) {
                if (--objects[object].work[2] <= 0)
                    objects[object].work[1] = 1;
            }
            break;
        case 8:
            if (!objects[object].unknown_7A) {
                objects[object].unknown_7A++;
                objects[object].age = 1;
                objects[object].speed.x = 0;
                objects[object].speed.y = 0;
                part = objects[object].work[17];
                part = remove_object_parts(part, objects[part].index, 2);
                objects[part].root = part;
                free_object_parts(part);
                objects[object].work[17] = objects[object].work[18] = -1;
                part = objects[object].work[16];
                part = remove_object_parts(part, objects[part].index, 1);
                objects[part].root = part;
                objects[part].argument = 0;
                explode_object(part);
                objects[object].work[16] = -1;
            }
            if (!(objects[object].age & 3)) {
                PLACE_ABOVE(place, objects[object].position, 0x400000);
                part = new_object(15, &place, 1, 0);
                if (part >= 0) {
                    objects[part].work[0] = slRandom();
                    objects[part].work[1] = (slRandom() & 4095) + 0x3000;
                    objects[part].work[2] = 24;
                }
            }
            if (objects[object].age <= 32) {
                if (objects[object].age == 32) {
                    part = objects[object].work[12];
                    part = remove_object_parts(part, objects[part].index, 4);
                    objects[part].root = part;
                    free_object_parts(part);
                    objects[object].work[12] = objects[object].work[13] = objects[object].work[14] = objects[object].work[15] = -1;
                    objects[object].speed.y = 0;
                    foot = objects[object].work + 8;
                    for (i = 0; i < 4; i++) {
                        part = *foot++;
                        objects[part].turn_order = 7;
                        objects[part].position.y += 0x640000;
                        objects[part].offset.y -= 0x640000;
                        objects[part].work[4] = 256;
                        objects[part].argument = 0;
                        objects[part].work[0] = objects[part].work[1] = 0;
                    }
                }
            } else {
                objects[object].speed.y += 0x6000;
                if (objects[object].age == 64) {
                    part = objects[object].work[8];
                    part = remove_object_parts(part, objects[part].index, 4);
                    objects[part].root = part;
                    set_parts_argument(part, 0);
                    scatter_object(part);
                    objects[object].work[8] = objects[object].work[9] = objects[object].work[10] = objects[object].work[11] = -1;
                    free_object_parts(object);
                    part = object;
                    while (part >= 0) {
                        objects[part].hidden = 1;
                        part = objects[part].after;
                    }
                    new_object(24, &objects[object].position, 3, 0);
                    return;
                }
                if (objects[object].age > 64) {
                    if (!object_destroyed[128])
                        free_object_parts(object);
                    return;
                }
            }
            break;
        }
    }
    slPushUnitMatrix();
    if (!objects[object].work[31]) {
        low = 0;
        i = 0;
        height = 0;
        angle = 0;
        part = objects[object].work[8];
        if (objects[part].work[0]) {
            height += objects[part].position.y;
            i++;
        } else {
            low += objects[part].position.y;
            angle++;
        }
        part = objects[object].work[9];
        if (objects[part].work[0]) {
            height += objects[part].position.y;
            i++;
        } else {
            low += objects[part].position.y;
            angle++;
        }
        part = objects[object].work[10];
        if (objects[part].work[0]) {
            height += objects[part].position.y;
            i++;
        } else {
            low += objects[part].position.y;
            angle++;
        }
        part = objects[object].work[11];
        if (objects[part].work[0]) {
            height += objects[part].position.y;
            i++;
        } else {
            low += objects[part].position.y;
            angle++;
        }
        if (!i) {
            height = low;
            i = angle;
        }
        height = height / i - 0x880000;
        height -= objects[object].position.y;
        objects[object].speed.y = height >> 4;
    }
    rotate_matrix(objects[object].turn_order, &objects[object].angle);
    if (!objects[object].work[6]) {
        slCalcPoint(objects[object].speed.x, objects[object].speed.y, objects[object].speed.z, &place);
        add_to_vector(&objects[object].position, &place);
    }
    slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
    giant_move_foot(objects[object].work[8]);
    giant_move_foot(objects[object].work[9]);
    giant_move_foot(objects[object].work[10]);
    giant_move_foot(objects[object].work[11]);
    giant_join_leg(objects[object].work[8], objects[object].work[12]);
    giant_join_leg(objects[object].work[9], objects[object].work[13]);
    giant_join_leg(objects[object].work[10], objects[object].work[14]);
    giant_join_leg(objects[object].work[11], objects[object].work[15]);
    giant_gun_task(objects[object].work[20]);
    giant_gun_task(objects[object].work[21]);
    giant_gun_task(objects[object].work[22]);
    slPopMatrix();
    part = objects[object].work[16];
    if (part >= 0) {
        objects[part].age++;
        switch (objects[part].step) {
        case 0:
            objects[part].work[8] = objects[object].angle.y;
            objects[part].work[10] = objects[part].work[17];
            objects[objects[object].work[19]].work[3] = 0;
            if (objects[object].work[6])
                objects[part].step++;
            break;
        case 1:
            if (!objects[object].work[7]) {
                objects[object].work[7] = 384;
                objects[part].age = 1;
            }
            get_angles_to_player(&objects[part].matrix.place, &(*(GiantObject *)&objects[part]).aim);
            i = objects[object].work[19];
            get_angles_to_player(&objects[i].matrix.place, &(*(GiantObject *)&objects[i]).gun_aim);
            objects[part].work[10] = objects[part].work[17] - 160;
            if (objects[object].work[19] >= 0) {
                if ((objects[part].age & 255) == 64)
                    objects[part].work[31] = new_object(34, &objects[part].position, objects[object].work[19], 0);
                else if ((objects[part].age & 255) == 192) {
                    i = objects[part].work[31];
                    if (i >= 0) {
                        objects[i].work[31] = 1;
                        objects[part].work[31] = -1;
                    }
                }
            }
            if ((objects[part].age & 255) == 224) {
                objects[part].step = 0;
                objects[object].work[6] = 0;
            }
            break;
        }
        objects[part].angle.y = turn_angle(objects[part].angle.y, objects[part].work[8], 256);
        height = objects[part].work[10] << 16;
        if (height != objects[part].position.y) {
            if (height > objects[part].position.y)
                objects[part].position.y += 0x20000;
            else
                objects[part].position.y -= 0x20000;
        }
        i = objects[object].work[17];
        height = objects[part].position.y - objects[i].position.y;
        height -= 0x80000;
        if (height < 0)
            height = -height;
        objects[i].scale.y = slDivFX(0x500000, height);
        part = objects[object].work[19];
        if (part >= 0) {
            angle = objects[part].angle.z;
            i = objects[part].work[3] - angle;
            if (i >= 0) {
                ANGLE old = angle;

                angle = i <= 256 ? angle + i : old + 256;
                if (angle > 0x4000)
                    angle = 0x4000;
            } else {
                ANGLE old = angle;

                angle = i >= -256 ? angle + i : old - 256;
                if (angle < -0x3000)
                    angle = -0x3000;
            }
            objects[part].angle.z = angle;
        }
        if (objects[object].work[7])
            objects[object].work[7]--;
        part = objects[object].work[18];
        objects[part].position.y = (objects[part].work[17] << 16) + slMulFX(slSin(objects[part].work[0]), 0x80000);
        objects[part].work[0] += 2048;
    }
    if (!objects[object].work[31]) {
        targets[objects[object].argument].x = objects[object].position.x;
        targets[objects[object].argument].z = objects[object].position.z;
        part = objects[object].work[6] + 1;
        giant_states[objects[object].argument] = part;
        if (!objects[objects[object].work[16]].life) {
            targets_left--;
            message_wanted = 1;
            if (targets_left == 1)
                music_fade_to(2, 32);
            if (!targets_left)
                object_destroyed[128] = 1;
            say_line(2, 0);
            objects[object].work[1] = 0;
            objects[object].work[31] = 1;
            objects[object].work[6] = objects[object].work[7] = 0;
            objects[object].step = 8;
            objects[object].unknown_7A = 0;
            object_destroyed[objects[object].argument] = 1;
            object_destroyed[objects[object].argument + 8] = -1;
            part = object;
            while (part >= 0) {
                objects[part].hit_by &= 0x7F7F;
                objects[part].life = 0;
                part = objects[part].after;
            }
        }
        angle = 0;
        part = objects[object].work[19];
        if (part >= 0) {
            objects[object].work[19] = giant_check_part(part);
            if (objects[object].work[19] < 0)
                angle = 1;
        }
        objects[object].work[20] = giant_check_part(objects[object].work[20]);
        objects[object].work[21] = giant_check_part(objects[object].work[21]);
        objects[object].work[22] = giant_check_part(objects[object].work[22]);
        if (flat_distance_to_player(&objects[object].position) > 0x6000000) {
            giant_states[objects[object].argument] &= 240;
            free_object_parts(object);
            angle = 1;
        }
        if (angle) {
            part = objects[object].work[16];
            i = objects[part].work[31];
            if (i >= 0) {
                objects[i].work[31] = -1;
                objects[part].work[31] = -1;
            }
        }
    }
}


