/* Boss */
#include "stage.h"

typedef struct {
    Vector *points;
    u32 point_count;
    void *polygons;
    u32 polygon_count;
    s32 (*attributes)[3];
} Model;
extern Object objects[112];
extern s16 boss6_poses[][21][6];
extern Player player;
extern Vector boss6_trail_points[];
extern Model boss6_trail_model, *boss6_trail_models;
extern s32 boss6_trail_attributes[][3];
extern Shot shots[64];
extern u32 slSquart();
extern s32 sound_play_at_2(), slMulFX(), free_object_parts(), check_far(), angles_to_vector(), slPushMatrix(), slPopMatrix(), slCalcPoint();
extern s32 turn_angle(), check_far_shot(), check_map(), distance_to_player(), get_angles_to_player(), slRandom(), add_to_vector();
extern void slLoadMatrix();

void boss6_set_pose(s8 object, s16 pose)
{
    s16 part;

    part = 0;
    object = objects[object].after;
    while (object >= 0) {
        objects[object].speed.x = boss6_poses[pose][part][0] * 0x10000;
        objects[object].speed.y = boss6_poses[pose][part][1] * 0x10000;
        objects[object].speed.z = boss6_poses[pose][part][2] * 0x10000;
        objects[object].work[29] = boss6_poses[pose][part][3];
        objects[object].work[30] = boss6_poses[pose][part][4];
        objects[object].work[31] = boss6_poses[pose][part][5];
        part++;
        object = objects[object].after;
    }
}

s32 boss6_hit_often(s8 number)
{
    if (objects[number].life != objects[number].work[30]) {
        objects[number].work[28]++;
        objects[number].work[29] = 8;
        objects[number].work[30] = objects[number].life;
    } else if (objects[number].work[29] && !(--objects[number].work[29]))
        objects[number].work[28] = 0;
    if (objects[number].work[28] > 8) {
        objects[number].work[28] = 0;
        return 1;
    }
    return 0;
}

s32 boss6_player_range(s8 object)
{
    s16 x, z;
    s32 distance, range;

    x = objects[object].position.x - player.position.x >> 16;
    z = objects[object].position.z - player.position.z >> 16;
    distance = slSquart(x * x + z * z) * 0x10000;
    if (distance < 0x2000000)
        range = 0;
    else if (distance < 0x4000000)
        range = 1;
    else
        range = 2;
    return range;
}

void obj_boss6_bomb(s8 object)
{
    Vector unused;

    if (objects[object].flags > 0) {
        objects[object].flags |= -32640;
        objects[object].shape = 0;
        objects[object].radius = 16;
        objects[object].model = 574;
        objects[object].color = 0x3900;
        objects[object].sprite_flags = 0;
        objects[object].sprite_scale = 0x20000;
        objects[object].turn_order = 7;
        objects[object].damage = 64;
        objects[object].damage_type = 4;
        objects[object].work[0] = 2;
        angles_to_vector(objects[object].angle.y, objects[object].angle.z, 0x200000, &objects[object].speed);
        sound_play_at_2(29, &objects[object].position);
    } else
        switch (objects[object].step) {
        case 0:
            objects[object].frame++;
            if (!(--objects[object].work[0])) {
                objects[object].flags &= -129;
                objects[object].hit_by |= 128;
                objects[object].model = 118;
                objects[object].frame = 0;
                objects[object].step++;
                objects[object].damage_type = 5;
            }
            break;
        case 1:
            objects[object].position.x += objects[object].speed.x;
            objects[object].position.y += objects[object].speed.y;
            objects[object].position.z += objects[object].speed.z;
            if (objects[object].position.y > 0) {
                objects[object].position.y = 0;
                objects[object].step++;
                objects[object].model = 116;
                objects[object].work[0] = 0x4000;
                objects[object].angle.z = 0;
                objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = 0x20000));
                objects[object].damage = 256;
                sound_play_at_2(28, &objects[object].position);
            } else if (check_far(&objects[object].position) < 0)
                free_object_parts(object);
            break;
        case 2:
            objects[object].hit |= 1;
            objects[object].scale.x += objects[object].work[0];
            if (objects[object].work[0] > 0 && objects[object].scale.x > 0x60000)
                objects[object].work[0] = -0x8000;
            if (objects[object].work[0] < 0 && objects[object].scale.x <= 0xFFFF)
                free_object_parts(object);
            objects[object].scale.y = (objects[object].scale.z = objects[object].scale.x);
            objects[object].radius = slMulFX(0x280000, objects[object].scale.x) >> 16;
            objects[object].angle.y += 0x1000;
            break;
        }
}

void obj_boss6_sword_trail(s8 object)
{
    Vector unused;
    s8 i, boss;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x8000;
        objects[object].shape = 0;
        objects[object].radius = 256;
        objects[object].model = 127;
        boss6_trail_models = &boss6_trail_model;
        objects[object].hidden = -1;
        objects[object].work[0] = 9;
        objects[object].work[2] = 16;
        sound_play_at_2(16, &objects[object].position);
        return;
    }
    boss = objects[object].argument;
    slPushMatrix();
    slLoadMatrix(&objects[boss].matrix);
    if (objects[object].work[2]) {
        slCalcPoint(0, -0x200000, 0, &boss6_trail_points[objects[object].work[1]]);
        boss6_trail_points[objects[object].work[1]].x -= objects[object].position.x;
        boss6_trail_points[objects[object].work[1]].y -= objects[object].position.y;
        boss6_trail_points[objects[object].work[1]].z -= objects[object].position.z;
        slCalcPoint(0, 0x200000, 0, &boss6_trail_points[objects[object].work[1] + 1]);
        boss6_trail_points[objects[object].work[1] + 1].x -= objects[object].position.x;
        boss6_trail_points[objects[object].work[1] + 1].y -= objects[object].position.y;
        boss6_trail_points[objects[object].work[1] + 1].z -= objects[object].position.z;
        objects[object].work[1] += 2;
        objects[object].work[2]--;
    } else {
        slCalcPoint(0, -0x200000, 0, &boss6_trail_points[objects[object].work[1] - 2]);
        boss6_trail_points[objects[object].work[1] - 2].x -= objects[object].position.x;
        boss6_trail_points[objects[object].work[1] - 2].y -= objects[object].position.y;
        boss6_trail_points[objects[object].work[1] - 2].z -= objects[object].position.z;
        slCalcPoint(0, 0x200000, 0, &boss6_trail_points[objects[object].work[1] - 1]);
        boss6_trail_points[objects[object].work[1] - 1].x -= objects[object].position.x;
        boss6_trail_points[objects[object].work[1] - 1].y -= objects[object].position.y;
        boss6_trail_points[objects[object].work[1] - 1].z -= objects[object].position.z;
    }
    slPopMatrix();
    if (!objects[object].work[0]) {
        for (i = 0; i < objects[object].work[1]; i++) {
            boss6_trail_points[i].x = boss6_trail_points[i + 2].x;
            boss6_trail_points[i].y = boss6_trail_points[i + 2].y;
            boss6_trail_points[i].z = boss6_trail_points[i + 2].z;
        }
        objects[object].work[1] -= 2;
        if (objects[object].work[1] < 4)
            free_object_parts(object);
    } else
        objects[object].work[0]--;
    boss6_trail_model.point_count = objects[object].work[1];
    boss6_trail_model.polygon_count = boss6_trail_model.point_count - 2 >> 1;
    boss6_trail_model.attributes = &boss6_trail_attributes[8 - boss6_trail_model.polygon_count];
    if (boss6_trail_model.point_count < 4)
        objects[object].hidden = -1;
    else
        objects[object].hidden = 0;
}

void obj_boss6_jet(s8 object)
{
    Vector unused;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x8000;
        objects[object].matrix_flags |= 1;
        objects[object].shape = 0;
        objects[object].radius = 512;
        objects[object].model = 121;
        if (!objects[object].argument)
            objects[object].scale.x = (objects[object].speed.x = 0x8000);
        else
            objects[object].scale.x = (objects[object].speed.x = (objects[object].scale.y = (objects[object].scale.z = 0x20000)));
        objects[object].turn_order = 13;
        objects[object].work[0] = 1;
    } else {
        if (!objects[object].argument) {
            objects[object].speed.x += objects[object].work[0] * 0x4000;
            if (!objects[object].speed.x)
                free_object_parts(object);
            if (objects[object].speed.x > 0x1FFFF)
                objects[object].work[0] = -2;
            objects[object].scale.x = objects[object].speed.x ^ 0x8000;
        } else {
            objects[object].scale.x ^= 0x10000;
            objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[30], 512);
            objects[object].angle.z = turn_angle(objects[object].angle.z, objects[object].work[31], 512);
        }
        objects[object].angle.x += 3072;
    }
}

void shot_boss6_bolt(s8 shot)
{
    s16 values[2];
    s16 step2;

    if (shots[shot].flags > 0) {
        shots[shot].flags |= -32640;
        shots[shot].radius = 16;
        shots[shot].model = 577;
        shots[shot].color = 0x3900;
        shots[shot].damage = 128;
        shots[shot].damage_type = 1;
        shots[shot].sprite_scale = 0x40000;
        shots[shot].work[1] = shots[shot].argument & 255;
        sound_play_at_2(18, &shots[shot].position);
    } else if (shots[shot].step > 0 && (check_map(&shots[shot].position) || shots[shot].position.y > 0 || shots[shot].hit & 0x8080)) {
        shots[shot].flags &= 0x7FFF;
        shots[shot].kind = 4;
        shots[shot].argument = 4;
    } else {
        if (check_far_shot(&shots[shot].position) < 0)
            shots[shot].flags = 0;
        switch (shots[shot].step) {
        case 0:
            if (++shots[shot].frame == 2) {
                shots[shot].flags &= -129;
                shots[shot].hits |= 128;
                shots[shot].model = 117;
                shots[shot].frame = 0;
                shots[shot].turn_order = 7;
                shots[shot].step++;
            }
            break;
        case 1:
            if (distance_to_player(&shots[shot].position) <= 0x1FFFFFF) {
                shots[shot].step++;
                shots[shot].age = 0xFFFF;
                shots[shot].work[0] = 32;
            }
            break;
        case 2:
            if (shots[shot].work[0]) {
                get_angles_to_player(&shots[shot].position, values);
                shots[shot].angle.y = turn_angle(shots[shot].angle.y, values[0], 128);
                shots[shot].angle.z = turn_angle(shots[shot].angle.z, values[1], 128);
                shots[shot].work[0]--;
            }
            break;
        }
        step2 = shots[shot].step;
        if (step2 && step2 > 0) {
            angles_to_vector(shots[shot].angle.y, shots[shot].angle.z, shots[shot].work[1] * 0x10000, &shots[shot].speed);
            shots[shot].position.x += shots[shot].speed.x;
            shots[shot].position.y += shots[shot].speed.y;
            shots[shot].position.z += shots[shot].speed.z;
        }
    }
}

void shot_boss6_missile(u8 shot)
{
    Vector unused;
    ANGLE angles[2];

    if (shots[shot].flags > 0) {
        shots[shot].flags |= -0x8000;
        shots[shot].hits |= -32640;
        shots[shot].radius = 8;
        shots[shot].model = 119;
        shots[shot].turn_order = 7;
        shots[shot].damage = 128;
        shots[shot].damage_type = 2;
        shots[shot].work[1] = shots[shot].argument & 255;
        if (!shots[shot].work[1])
            shots[shot].work[1] = 8;
        angles_to_vector(shots[shot].angle.y, shots[shot].angle.z, shots[shot].work[1] * 0x10000, &shots[shot].speed);
        shots[shot].work[0] = 120;
        shots[shot].work[2] = 0;
        shots[shot].work[3] = 0;
        shots[shot].work[4] = shots[shot].work[1] * 16;
        shots[shot].work[7] = shots[shot].argument >> 8;
        sound_play_at_2(30, &shots[shot].position);
    } else {
        if (check_far_shot(&shots[shot].position) < 0)
            shots[shot].flags = 0;
        if (shots[shot].step != 2 && (shots[shot].hit & 0xC080 || check_map(&shots[shot].position))) {
            shots[shot].flags |= 128;
            shots[shot].hits &= 0x7F7F;
            shots[shot].speed.x = 0;
            shots[shot].speed.y = 0;
            shots[shot].speed.z = 0;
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
            if (!shots[shot].work[7]) {
                shots[shot].step++;
                shots[shot].work[5] = 0;
            } else
                shots[shot].work[7]--;
            break;
        case 1:
            if (!shots[shot].work[5]) {
                get_angles_to_player(&shots[shot].position, angles);
                shots[shot].work[2] = angles[0];
                shots[shot].work[3] = angles[1];
                shots[shot].work[5] = (slRandom() & 7) + 8;
            } else
                shots[shot].work[5]--;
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

void obj_boss6_snow_spray(u8 object)
{
    s32 sizes[3] = {0x40000, 0x20000, 0x20000};
    u16 speed;

    if (objects[object].flags > 0) {
        objects[object].flags |= -0x8000;
        objects[object].height = 200;
        speed = (objects[object].argument & 0xFF00) >> 8;
        objects[object].argument &= 3;
        objects[object].turn_order = 2;
        objects[object].model = objects[object].argument + 124;
        objects[object].scale.x = (objects[object].scale.y = (objects[object].scale.z = sizes[objects[object].argument]));
        angles_to_vector(objects[object].angle.y, 0, speed * 0x10000, &objects[object].speed);
        objects[object].age = 1;
    } else {
        switch (objects[object].argument) {
        case 0:
            objects[object].scale.y -= 0x8000;
            objects[object].scale.z -= 0x8000;
            add_to_vector(&objects[object].position, &objects[object].speed);
            break;
        case 1:
            objects[object].scale.y -= 0x8000;
            objects[object].scale.x += 0x4000;
            objects[object].scale.z += 0x4000;
            break;
        case 2:
            objects[object].scale.y -= 0x4000;
            objects[object].scale.x += 0x2000;
            add_to_vector(&objects[object].position, &objects[object].speed);
            break;
        }
        if (objects[object].age == 4)
            free_object_parts(object);
    }
}
