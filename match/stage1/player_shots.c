/* Player shots */
#include "stage.h"

extern PlayerShot player_shots[48];
extern Object objects[112];
extern Player player;
extern u16 target, camera;
extern s16 blast_hits, chain_count, chain_count_before, chain_count_ended, stage_result, items_made, items_taken, shot_blast_count, frame_count;
extern s16 stage;
extern s32 chain_points, chain_points_to_add, player_shot_routines[], sword_trail_model[];
extern s8 free_player_effect_list[], free_player_shot_list[], free_player_effect_count[];
extern u8 free_player_shot_count[], free_player_shots[], bezier_points[], WORK_RAM_LOW[], sword_trail_attributes[], player_shot_parts[];
extern Blast shot_blasts[];
extern s32 rotate_matrix(), slGetMatrix(), slPopMatrix(), slPushMatrix(), slSquart(), get_chain_points(), make_player_shot_blasts(), say_line();
extern s32 slCos(), slMulFX(), slSin(), slAtan(), check_map(), get_ground_type(), sound_play_at(), add_player_shot_parts();
extern s32 cut_player_shot_parts(), free_player_shot(), slDivFX(), angles_to_vector(), get_map_height(), ask_player_shot_blast(), random();
extern s32 new_player_shot();
extern void slLoadMatrix(), slLoadTranslate(), slTranslate(), slUnitAngle(), slUnitMatrix(), run_player_shot();

void make_player_shot_matrices(void)
{
    u8 values[3072];
    u8 i, value, value2;
    s32 shot, shot2;
    s8 parts2;

    slPushMatrix();
    for (i = 0; 47 >= i; i++) {
        if (player_shots[i].flags & 1 && player_shots[i].flags & 2 && player_shots[i].flags < 0) {
            slUnitMatrix(0);
            slLoadTranslate(player_shots[i].position.x, player_shots[i].position.y, player_shots[i].position.z);
            rotate_matrix(player_shots[i].turn_order, &player_shots[i].angle);
            slGetMatrix(&player_shots[i].matrix);
            if (player_shots[i].parts > 1) {
                slGetMatrix(values);
                shot = i;
                value = 0;
                parts2 = player_shots[i].parts;
                for (;;) {
                    value2 = parts2;
                    if (value >= value2 - 1)
                        break;
                    shot = (u8)player_shots[shot].after;
                    slLoadMatrix((u8 *)values + player_shots[shot].parent * 12 * 4);
                    if ((s8)player_shots[shot].matrix_flags < 0)
                        slUnitAngle(0);
                    if (player_shots[shot].matrix_flags < 0) {
                        shot2 = shot;
                        slLoadTranslate(player_shots[shot2].position.x, player_shots[shot2].position.y, player_shots[shot2].position.z);
                    } else
                        slTranslate(player_shots[shot].position.x, player_shots[shot].position.y, player_shots[shot].position.z);
                    rotate_matrix(player_shots[shot].turn_order, &player_shots[shot].angle);
                    slGetMatrix(&player_shots[shot].matrix);
                    slGetMatrix((u8 *)values + player_shots[shot].index * 12 * 4);
                    value++;
                    parts2 = player_shots[i].parts;
                }
            }
        }
    }
    slPopMatrix();
}

void choose_homing_targets(void)
{
    u8 followed[113];
    u8 waiting[48];
    Point way;
    s16 count, i, best, j, n;
    s32 near, far;

    count = 0;
    for (i = 0; i < 112; i++)
        followed[i] = 0;
    for (i = 0; i < 40; i++) {
        if (player_shots[i].kind == 6 && (player_shots[i].flags & 0x8002) == 0x8002) {
            n = player_shots[i].target;
            if (n >= 0)
                followed[n]++;
            else {
                waiting[count] = i;
                count++;
            }
        }
    }
    if (count) {
        best = -1;
        near = 1024;
        for (i = 0; i < 112; i++) {
            if (objects[i].flags & 1 && !(objects[i].hit & 0x100) && objects[i].hit_by & 0x8000 && objects[i].kind > 7 && objects[i].life > 0) {
                way.x = (u32)(objects[i].matrix.place.x - player.position.x) >> 16;
                way.y = (u32)(objects[i].matrix.place.y - player.position.y) >> 16;
                way.z = (u32)(objects[i].matrix.place.z - player.position.z) >> 16;
                far = way.x * way.x + way.y * way.y;
                far += way.z * way.z;
                far = slSquart(far);
                if (followed[i])
                    far += (followed[i] + 1) * 256;
            } else
                far = 0x20000000;
            if (far < near) {
                best = i;
                near = far;
            }
        }
        if (best >= 0)
            for (j = 0; j < count; j++) {
                i = waiting[j];
                player_shots[i].target = best, j, n;
            }
    }
}

void player_shot_task(void)
{
    s8 i, count, last, n;
    s16 flags;

    count = (i = 0);
    free_player_shot_list[0] = count;
    for (; i < 40; i++) {
        if (!player_shots[i].flags)
            free_player_shots[count++] = i;
    }
    free_player_shot_count[0] = count;
    i = (count = 40);
    free_player_effect_list[0] = count;
    for (; i < 48; i++) {
        if (!player_shots[i].flags)
            free_player_shots[count++] = i;
    }
    free_player_effect_count[0] = count - free_player_effect_list[0];
    make_player_shot_blasts();
    blast_hits = 0;
    for (count = 0; count < 48; count++) {
        if (player_shots[count].flags & 1 && player_shots[count].flags & 2) {
            run_player_shot(player_shot_routines[player_shots[count].kind], count);
            player_shots[count].age++;
        }
    }
    last = 48;
    for (count = 0; count < 40; count++) {
        if ((player_shots[count].flags & 0x8002) == 0x8002) {
            n = count;
            do {
                if (player_shots[n].hits & 0x8080) {
                    next_striking_shot[last] = n;
                    last = n;
                }
                n = player_shots[n].after;
            } while (n >= 0);
        }
    }
    next_striking_shot[last] = -1;
    choose_homing_targets();
    if (chain_count > 99)
        chain_count = 99;
    chain_count_ended = 0;
    if (!blast_hits) {
        chain_count_ended = chain_count;
        if (chain_count > 3 && chain_count_before <= chain_count && !stage_result)
            say_line(6, chain_count);
        if (chain_count > 0)
            chain_points = (chain_points_to_add = get_chain_points(chain_count));
        chain_count = (chain_count_before = 0);
    } else if (chain_count > 3 && !chain_count_before) {
        if (!stage_result)
            say_line(6, 0);
        chain_count_before = 8;
    }
}

void init_player_shots(void)
{
    s32 i;

    for (i = 0; i <= 47; i++) {
        player_shots[i].flags = 0;
        player_shots[i].hit = 0;
        player_shots[i].matrix_flags = 0;
        player_shots[i].hits = 0;
        player_shots[i].kind = 0;
        player_shots[i].radius = 0;
        player_shots[i].position.x = 0;
        player_shots[i].position.y = 0;
        player_shots[i].position.z = 0;
        player_shots[i].speed.x = 0;
        player_shots[i].speed.y = 0;
        player_shots[i].speed.z = 0;
        player_shots[i].offset.x = 0;
        player_shots[i].offset.y = 0;
        player_shots[i].offset.z = 0;
        player_shots[i].angle.x = 0;
        player_shots[i].angle.y = 0;
        player_shots[i].angle.z = 0;
        player_shots[i].scale.x = 0;
        player_shots[i].scale.y = 0;
        player_shots[i].scale.z = 0;
        player_shots[i].sprite_scale = 0;
        player_shots[i].turn_order = 0;
        player_shots[i].parts = 0;
        player_shots[i].root = 0;
        player_shots[i].before = 0;
        player_shots[i].after = 0;
        player_shots[i].index = 0;
        player_shots[i].parent = 0;
        player_shots[i].model = 0;
        player_shots[i].frame = 0;
        player_shots[i].sprite_flags = 0;
        player_shots[i].color = 0;
        player_shots[i].scale.x = 0x10000;
        player_shots[i].scale.y = 0x10000;
        player_shots[i].scale.z = 0x10000;
        player_shots[i].sprite_angle = 0;
        player_shots[i].step = 0;
        player_shots[i].damage = 0;
        player_shots[i].argument = 0;
        player_shots[i].age = 0;
        player_shots[i].swing_frames = 0;
        player_shots[i].work[0] = 0;
        player_shots[i].work[1] = 0;
        player_shots[i].work[2] = 0;
        player_shots[i].work[3] = 0;
        player_shots[i].work[4] = 0;
        player_shots[i].work[5] = 0;
        player_shots[i].target = 0;
        player_shots[i].more_work[0] = 0;
        player_shots[i].more_work[1] = 0;
        player_shots[i].more_work[2] = 0;
        player_shots[i].more_work[3] = 0;
        player_shots[i].more_work[4] = 0;
        player_shots[i].more_work[5] = 0;
        player_shots[i].more_work[6] = 0;
    }
    i = 0;
    free_player_shot_list[0] = i;
    free_player_shot_count[0] = 40;
    for (; i < 40; i++)
        free_player_shots[i] = i;
    free_player_effect_list[0] = i;
    free_player_effect_count[0] = 40;
    for (; i < 48; i++)
        free_player_shots[i] = i;
    next_striking_shot[48] = -1;
    shot_blast_count = 0;
    chain_count = (chain_count_before = (blast_hits = 0));
    chain_points = (chain_points_to_add = 0);
    chain_count_ended = 0;
    items_made = (items_taken = 0);
}

void move_player_shot(number)
    u8 number;
{
    player_shots[number].position.x += player_shots[number].speed.x;
    player_shots[number].position.y += player_shots[number].speed.y;
    player_shots[number].position.z += player_shots[number].speed.z;
}

void move_player_shot_back(u8 number)
{
    player_shots[number].position.x -= player_shots[number].speed.x;
    player_shots[number].position.y -= player_shots[number].speed.y;
    player_shots[number].position.z -= player_shots[number].speed.z;
}

void add_vectors(Vector *x_y_z, Vector *x_y_z2, Vector *where_to)
{
    where_to->x = x_y_z->x + x_y_z2->x;
    where_to->y = x_y_z->y + x_y_z2->y;
    where_to->z = x_y_z->z + x_y_z2->z;
}

void rotate_by_player(x_y_z, where_to)
    Vector *x_y_z;
    Vector *where_to;
{
    s16 pitch2, yaw2;
    s32 x2, product, product2, product3, product4, product5, product6;

    pitch2 = -(player.pitch + player.tilt);
    x2 = x_y_z->x;
    product = slMulFX(x_y_z->y, slCos(pitch2));
    product2 = product + slMulFX(x_y_z->z, slSin(pitch2));
    product3 = slMulFX(-x_y_z->y, slSin(pitch2));
    product4 = product3 + slMulFX(x_y_z->z, slCos(pitch2));
    yaw2 = -player.yaw;
    product5 = slMulFX(x2, slCos(yaw2));
    where_to->x = product5 - slMulFX(product4, slSin(yaw2));
    where_to->y = product2;
    product6 = slMulFX(x2, slSin(yaw2));
    where_to->z = product6 + slMulFX(product4, slCos(yaw2));
}

void pshot_angles_between(from, to, two_angles)
    Vector *from;
    Vector *to;
    s16 *two_angles;
{
    s32 dy;

    *two_angles = slAtan(to->x - from->x, to->z - from->z);
    dy = to->y - from->y;
    two_angles[1] = -slAtan(slSquart((s16)((u32)(to->x - from->x) >> 16) * (s16)((u32)(to->x - from->x) >> 16) + (s16)((u32)(to->z - from->z) >> 16) * (s16)((u32)(to->z - from->z) >> 16)) * 0x10000, dy);
}

s32 pshot_distance(position, position2)
    Vector *position;
    Vector *position2;
{
    Point value;

    value.x = (u32)(position2->x - position->x) >> 16;
    value.y = (u32)(position2->y - position->y) >> 16;
    value.z = (u32)(position2->z - position->z) >> 16;
    return slSquart(value.x * value.x + value.y * value.y + value.z * value.z) * 0x10000;
}

void pshot_gun(u8 shot)
{
    s32 value3, dx, dy, dz;
    Vector place;

    if (player_shots[shot].flags > 0) {
        player_shots[shot].flags |= -32640;
        player_shots[shot].hits |= -0x8000;
        player_shots[shot].radius = 16;
        player_shots[shot].model = 647;
        player_shots[shot].sprite_flags = 0;
        player_shots[shot].color = 384;
        player_shots[shot].sprite_angle = 0;
        player_shots[shot].turn_order = 0;
        player_shots[shot].damage = 16;
        if (player.form)
            place.x = (player_shots[shot].argument & 1) ? (0x100000) : (-0x100000);
        else
            place.x = 0;
        place.y = 0;
        place.z = 0x100000;
        rotate_by_player(&place, &player_shots[shot].position);
        add_vectors(&player_shots[shot].position, &player.position, &player_shots[shot].position);
        player_shots[shot].speed.z = (player.throttle >> 1) + 0x400000;
        rotate_by_player(&player_shots[shot].speed, &player_shots[shot].speed);
        player_shots[shot].hidden = 1;
        sound_play_at(5, &player_shots[shot].position);
    } else {
        player_shots[shot].hidden = 0;
        if (player_shots[shot].more_work[1]) {
            if (!(player_shots[shot].age & 3) && !(++player_shots[shot].frame & 3))
                player_shots[shot].flags = 0;
            player_shots[shot].sprite_angle += player_shots[shot].more_work[3];
        } else {
            if (player_shots[shot].hit < 0) {
                sound_play_at(11, &player_shots[shot].position);
                value3 = -1;
            } else {
                value3 = 0;
                if (check_map(&player_shots[shot].position)) {
                    sound_play_at(10, &player_shots[shot].position);
                    value3 = 1;
                    if (player_shots[shot].position.y > 0) {
                        if ((u8)get_ground_type(&player_shots[shot].position) == 192 || stage == 5)
                            player_shots[shot].more_work[2] = 1;
                    } else if (player_shots[shot].age > 2)
                        move_player_shot_back(shot);
                }
            }
            if (value3) {
                if (player_shots[shot].more_work[2]) {
                    player_shots[shot].model = 688;
                    player_shots[shot].color = 432;
                    if (stage == 2)
                        player_shots[shot].color = 384;
                    if (stage == 5)
                        player_shots[shot].color = 1920;
                    player_shots[shot].sprite_scale = 0x18000;
                    player_shots[shot].sprite_angle = 0;
                    player_shots[shot].more_work[3] = 0;
                    player_shots[shot].position.y = -0x100000;
                } else {
                    if (value3 > 0) {
                        player_shots[shot].model = 563;
                        player_shots[shot].color = 256;
                        player_shots[shot].more_work[3] = 1024;
                    } else {
                        player_shots[shot].model = 652;
                        if (!(player_shots[shot].hit & 1))
                            player_shots[shot].flags = 0;
                        player_shots[shot].more_work[3] = 0x1000;
                    }
                    player_shots[shot].sprite_scale = 0x10000;
                    player_shots[shot].sprite_angle = frame_count * 1024;
                }
                player_shots[shot].more_work[1] = 1;
                player_shots[shot].hits &= 0x7F7F;
                player_shots[shot].frame = 0;
                player_shots[shot].age = 0;
            } else {
                move_player_shot(shot);
                player_shots[shot].speed.y += 0x2000;
                if ((u16)player_shots[shot].radius < 40)
                    player_shots[shot].radius++;
                if (player_shots[shot].age > 12)
                    player_shots[shot].flags = 0;
            }
        }
        dx = player_shots[shot].position.x - player.position.x;
        if (dx < 0)
            dx = -dx;
        if (dx <= 0x6000000) {
            dy = player_shots[shot].position.y - player.position.y;
            if (dy < 0)
                dy = -dy;
            if (dy <= 0x6000000) {
                dz = player_shots[shot].position.z - player.position.z;
                if (dz < 0)
                    dz = -dz;
                if (dz > 0x6000000)
                    player_shots[shot].flags = 0;
            } else
                player_shots[shot].flags = 0;
        } else
            player_shots[shot].flags = 0;
    }
}

void pshot_flame(u8 shot)
{
    s32 value;
    s16 frame2;

    if (player_shots[shot].flags > 0) {
        player_shots[shot].flags |= -32640;
        player_shots[shot].hits |= -0x7800;
        player_shots[shot].radius = 20;
        player_shots[shot].model = 521;
        player_shots[shot].color = 256;
        player_shots[shot].damage = 48;
        player_shots[shot].frame = 0;
        player_shots[shot].argument = 0x4800;
        player_shots[shot].position.y -= 0x100000;
        player_shots[shot].speed.z = 0x100000;
        rotate_by_player(&player_shots[shot].speed, &player_shots[shot].speed);
        player_shots[shot].hidden = 1;
        player_shots[shot].sprite_scale = 0x10000;
        player_shots[shot].sprite_angle = -0x4000;
        sound_play_at(6, &player_shots[shot].position);
    } else {
        player_shots[shot].hidden = 0;
        if (player_shots[shot].more_work[1])
            player_shots[shot].flags = 0;
        else {
            if (player_shots[shot].age > 96)
                player_shots[shot].flags = 0;
            if (player_shots[shot].hit < 0)
                value = -1;
            else {
                value = 0;
                if (check_map(&player_shots[shot].position))
                    value = 1;
            }
            if (value)
                player_shots[shot].flags = 0;
            else {
                move_player_shot(shot);
                if ((u16)player_shots[shot].radius <= 31)
                    player_shots[shot].radius = player_shots[shot].radius + 1;
                if (!(player_shots[shot].age & 3)) {
                    frame2 = player_shots[shot].frame;
                    player_shots[shot].frame = frame2 + 1;
                    if ((u16)frame2 > 6)
                        player_shots[shot].flags = 0;
                }
            }
            player_shots[shot].sprite_angle += 2048;
        }
    }
}

void init_bezier_part(u8 number)
{
    s32 hits2;

    player_shots[number].matrix_flags |= -32640;
    hits2 = (s16)player_shots[number].hits | -30720;
    player_shots[number].hits = hits2;
    player_shots[number].more_work[1] = hits2;
    player_shots[number].radius = 16;
    player_shots[number].damage = 6;
    player_shots[number].sprite_flags = -0x8000;
    player_shots[number].argument = 0x3000;
    player_shots[number].model = 4;
    player_shots[number].turn_order = 7;
    player_shots[number].scale.x = 0x10000;
}

void pshot_bezier(u8 shot2)
{
    s32 *bezier_points_now;
    s32 shot, x2, i, cosine;
    Vector d;
    u8 parts2, parts3;
    u16 value, hits2;

    if (player_shots[shot2].flags > 0) {
        player_shots[shot2].flags |= -32640;
        player_shots[shot2].matrix_flags |= -32640;
        player_shots[shot2].hits |= -0x7800;
        player_shots[shot2].more_work[1] = player_shots[shot2].hits;
        player_shots[shot2].radius = 32;
        player_shots[shot2].damage = 6;
        player_shots[shot2].argument = 0x3000;
        player_shots[shot2].model = 652;
        player_shots[shot2].color = 432;
        player_shots[shot2].sprite_scale = 0x10000;
        shot = player_shots[shot2].after;
        do {
            init_bezier_part((u8)shot);
            shot = player_shots[shot].after;
        } while (shot >= 0);
    }
    if (!player_shots[shot2].step) {
        if (!player_shots[shot2].more_work[6]) {
            if (player_shots[shot2].parts <= 31) {
                i = add_player_shot_parts(shot2, 2);
                if (i >= 0) {
                    init_bezier_part((u8)i);
                    init_bezier_part((u8)player_shots[i].after);
                }
            }
        } else {
            parts2 = player_shots[shot2].parts;
            if (parts2 > 2)
                cut_player_shot_parts(shot2, parts2 - 1);
        }
        bezier_points_now = bezier_points;
        x2 = 0x10000;
        shot = shot2;
        while ((i = player_shots[shot].after) >= 0)
            shot = i;
        value = 0;
        for (i = 0; i < player_shots[shot2].parts; i++) {
            if (x2) {
                player_shots[shot].position.x = *(bezier_points_now++);
                player_shots[shot].position.y = *(bezier_points_now++);
                player_shots[shot].position.z = *(bezier_points_now++);
            } else
                bezier_points_now += 3;
            pshot_angles_between(&player_shots[shot].position, bezier_points_now, &player_shots[shot].angle.y);
            d.x = abs(player_shots[shot].position.x - bezier_points_now[0]);
            d.y = abs(player_shots[shot].position.y - bezier_points_now[1]);
            d.z = abs(player_shots[shot].position.z - bezier_points_now[2]);
            if (d.x >= d.z)
                if (d.x >= d.y) {
                    x2 = d.x;
                    cosine = slCos(player_shots[shot].angle.y);
                } else {
                    x2 = d.y;
                    cosine = slSin(player_shots[shot].angle.z);
                }
            else if (d.y < d.z) {
                x2 = d.z;
                cosine = slSin(player_shots[shot].angle.y);
            } else {
                x2 = d.y;
                cosine = slSin(player_shots[shot].angle.z);
            }
            x2 = slMulFX(0x12000, slDivFX(abs(cosine), x2) >> 5);
            player_shots[shot].scale.x = (x2 += 0x2000);
            player_shots[shot].hidden = 0;
            player_shots[shot].more_work[1] |= -0x8000;
            if (x2 > 0x6000) {
                value |= check_map(&player_shots[shot].position);
                shot = player_shots[shot].before;
                if (shot >= 0) {
                    player_shots[shot].hidden = 1;
                    player_shots[shot].more_work[1] &= 0x7FFF;
                }
            } else
                x2 = 0;
        }
        if (shot >= 0) {
            player_shots[shot2].position.x = *bezier_points_now;
            player_shots[shot2].position.y = bezier_points_now[1];
            player_shots[shot2].position.z = bezier_points_now[2];
            shot = player_shots[shot].before;
            while (shot >= 0) {
                player_shots[shot].hidden = 1;
                player_shots[shot].more_work[1] &= 0x7FFF;
                shot = player_shots[shot].before;
            }
        }
        player_shots[shot2].more_work[6] = (value |= check_map(&player_shots[shot2].position));
    } else {
        parts3 = player_shots[shot2].parts;
        if (parts3 > 2)
            cut_player_shot_parts(shot2, parts3 - 2);
        else
            free_player_shot(shot2);
    }
    if (player_shots[shot2].sprite_scale < 0x30000)
        player_shots[shot2].sprite_scale += 0x4000;
    player_shots[shot2].sprite_angle += 2048;
    player_shots[shot2].frame = (player_shots[shot2].frame + 1) & 1;
    i = player_shots[shot2].after;
    if (i >= 0) {
        i = player_shots[i].frame;
        i = (i + 1) & 3;
    }
    hits2 = (player_shots[shot2].age & 1) ? (0xFFFF) : (0x7F7F);
    shot = shot2;
    do {
        if ((player_shots[shot].hits = player_shots[shot].more_work[1]) < 0) {
            player_shots[shot].hits &= hits2;
            hits2 ^= 0x8080;
        }
        if (player_shots[shot].index)
            player_shots[shot].frame = i;
        shot = player_shots[shot].after;
    } while (shot >= 0);
    player_shots[shot2].hits |= -32640;
    player_shots[shot2].hidden = 0;
}

s32 interpolate(from, to, amount)
    s16 from;
    s16 to;
    s32 amount;
{
    return (s16)(from + ((u32)((to - from) * amount) >> 16));
}

void choose_bezier_targets(number)
    s32 number;
{
    s16 found[8];
    s32 far[112];
    s16 *points = (s16 *) 0x060B8000;
    Vector place;
    s32 i, count, d, n, near, best, j, m;

    place.x = player_shots[number].position.x;
    place.y = player_shots[number].position.y;
    place.z = player_shots[number].position.z;
    count = 0;
    for (i = 0; i < 112; i++) {
        if (objects[i].flags & 1 && !(objects[i].hit & 0x100) && objects[i].hit_by < 0 && objects[number].kind > 7 && objects[i].life > 0) {
            d = objects[i].matrix.place.x - place.x >> 16;
            n = d * d;
            d = objects[i].matrix.place.y - place.y >> 16;
            n += d * d;
            d = objects[i].matrix.place.z - place.z >> 16;
            n += d * d;
            if (n < 0x90000) {
                far[i] = n;
                points[count++] = i;
            }
        }
    }
    points[count] = -1;
    for (i = 0; i < 8; i++)
        found[i] = -1;
    m = 4;
    for (j = 0; j < 4; j++) {
        best = -1;
        near = 0x90000;
        count = 0;
        i = points[count++];
        while (i >= 0) {
            n = far[i];
            if (n < near) {
                near = n;
                best = i;
            }
            i = points[count++];
        }
        if (best < 0)
            break;
        found[m++] = best;
        far[best] = 0x800000;
    }
    i = number;
    while (player_shots[i].after >= 0)
        i = player_shots[i].after;
    for (count = 0; count < 4; count++) {
        player_shots[i].work[0] = found[--m];
        i = player_shots[i].before;
    }
}

void pshot_ring(u8 shot)
{
    s16 target2;

    if (player_shots[shot].flags > 0) {
        player_shots[shot].flags |= -0x8000;
        player_shots[shot].model = 16;
        player_shots[shot].turn_order = 12;
        if (!player_shots[shot].argument) {
            player_shots[shot].work[0] = 24;
            player_shots[shot].work[1] = 4;
            player_shots[shot].work[2] = 24;
            player_shots[shot].work[3] = 4;
            player_shots[shot].work[4] = 16;
            player_shots[shot].work[5] = -1;
            player_shots[shot].age = 65520;
        }
        target2 = player_shots[shot].target;
        if (target2)
            angles_to_vector(player_shots[shot].angle.y, player_shots[shot].angle.x, &player_shots[shot].speed, target2 * 256);
        player_shots[shot].angle.y += 0x4000;
    }
    player_shots[shot].scale.x = player_shots[shot].work[0] * 256;
    player_shots[shot].scale.y = player_shots[shot].work[2] * 256;
    player_shots[shot].scale.z = player_shots[shot].work[4] * 256;
    player_shots[shot].work[0] += player_shots[shot].work[1];
    player_shots[shot].work[2] += player_shots[shot].work[3];
    player_shots[shot].work[4] += player_shots[shot].work[5];
    if (player_shots[shot].target)
        move_player_shot(shot);
    player_shots[shot].angle.z += 2048;
    if (!player_shots[shot].age)
        player_shots[shot].flags = 0;
}

void pshot_hit_flash(u8 shot)
{
    if (player_shots[shot].flags > 0) {
        player_shots[shot].flags |= -0x8000;
        player_shots[shot].model = 24;
        player_shots[shot].turn_order = 6;
        player_shots[shot].offset.x = WORK_RAM_LOW;
        player_shots[shot].scale.z = 0x14000;
        player_shots[shot].scale.y = 0x14000;
        player_shots[shot].scale.x = 0x14000;
    }
    player_shots[shot].position.x = player.position.x;
    player_shots[shot].position.y = player.position.y;
    player_shots[shot].position.z = player.position.z;
    player.hit_flash = -1;
    if (player_shots[shot].age) {
        player_shots[shot].frame++;
        if (player_shots[shot].frame > 7)
            free_player_shot(shot);
    }
}

void pshot_ring_around(u8 shot)
{
    if (player_shots[shot].flags > 0) {
        player_shots[shot].flags |= -0x8000;
        player_shots[shot].model = 16;
        player_shots[shot].turn_order = 12;
        player_shots[shot].work[4] = 272;
        player_shots[shot].work[5] = -16;
        player_shots[shot].angle.y += 0x4000;
        player_shots[shot].more_work[1] = 0;
        if (player_shots[shot].argument) {
            player_shots[shot].work[4] -= 32;
            player_shots[shot].more_work[1] += 0x1000;
            player_shots[shot].age += 2;
        }
    }
    player_shots[shot].position.x = player.position.x;
    player_shots[shot].position.y = player.position.y;
    player_shots[shot].position.z = player.position.z;
    player_shots[shot].scale.x = slMulFX(0x4000, slSin(player_shots[shot].more_work[1]));
    player_shots[shot].scale.y = player_shots[shot].scale.x;
    player_shots[shot].offset.z = slMulFX(-0x200000, slCos(player_shots[shot].more_work[1])) + 0x80000;
    player_shots[shot].scale.z = player_shots[shot].work[4] * 16;
    player_shots[shot].work[4] += player_shots[shot].work[5];
    player_shots[shot].more_work[1] += 1024;
    player_shots[shot].angle.z += 2048;
    if (player_shots[shot].argument)
        player_shots[shot].more_work[1] -= 256;
    if (player_shots[shot].age > 17)
        player_shots[shot].flags = 0;
}

void pshot_thruster(u8 shot)
{
    s16 value[6][8] = {678, 384, -0x8000, 0, 20, 0, 2, 0, 678, 384, -0x7FFF, 24, 20, 2, 2, -0x2000, 678, 384, -0x8000, -24, 20, -2, 2, 0x2000, 678, 384, -0x8000, 0, 28, 0, 2, 0, 684, 384, -0x7FFF, 32, -20, 2, 0, 0, 684, 384, -0x8000, -32, -20, -2};
    s16 index;

    if (player_shots[shot].flags > 0) {
        player_shots[shot].flags |= -32640;
        player_shots[shot].argument &= 7;
        index = player_shots[shot].argument;
        player_shots[shot].model = value[index][0];
        player_shots[shot].color = value[index][1];
        player_shots[shot].sprite_flags = value[index][2];
        player_shots[shot].offset.x = value[index][3] * 0x10000;
        player_shots[shot].offset.y = value[index][4] * 0x10000;
        player_shots[shot].work[0] = value[index][5];
        player_shots[shot].work[1] = value[index][6];
        player_shots[shot].sprite_angle = value[index][7];
        player_shots[shot].sprite_scale = 0x18000;
        player_shots[shot].offset.z = -0x20000;
    } else {
        player_shots[shot].position.x = player.position.x;
        player_shots[shot].position.y = player.position.y;
        player_shots[shot].position.z = player.position.z;
        if (!(player_shots[shot].age & 1) && !(++player_shots[shot].frame & 3))
            player_shots[shot].flags = 0;
        player_shots[shot].offset.x += player_shots[shot].work[0] * 0x10000;
        player_shots[shot].offset.y += player_shots[shot].work[1] * 0x10000;
    }
}

void pshot_explosion(u8 shot)
{
    s16 looks[4][3] = {{513, 256, 28}, {521, 256, 27}, {529, 256, 26}, {537, 256, 25}};
    s16 size;

    if (player_shots[shot].flags > 0) {
        player_shots[shot].flags |= 0x8080;
        size = (player_shots[shot].argument & 0x3000) >> 12;
        if (!(player_shots[shot].argument & 15))
            sound_play_at(looks[size][2], &player_shots[shot].position);
        player_shots[shot].model = looks[size][0];
        player_shots[shot].color = looks[size][1];
        player_shots[shot].sprite_scale = 0x18000;
    } else if (!(player_shots[shot].age & 1) && !(++player_shots[shot].frame & 7))
        player_shots[shot].flags = 0;
}

void pshot_shadow(u8 shot)
{
    s16 height;

    if (player_shots[shot].flags > 0) {
        player_shots[shot].flags |= -0x8000;
        player_shots[shot].model = 17;
        player_shots[shot].turn_order = 2;
    }
    player_shots[shot].position.x = player.position.x;
    player_shots[shot].position.z = player.position.z;
    height = get_map_height(&player_shots[shot].position);
    player_shots[shot].position.y = -((height & 127) * 16 + ((u32)(height & 0x7F00) >> 4)) * 0x10000;
    if (player.position.y > player_shots[shot].position.y)
        player_shots[shot].position.y = 0;
    player_shots[shot].angle.y = -player.yaw;
    if (player.form) {
        player_shots[shot].scale.x = 0x10000;
        player_shots[shot].scale.z = 0x18000;
    } else {
        player_shots[shot].scale.x = 0x10000;
        player_shots[shot].scale.z = 0x10000;
    }
}

void pshot_bomb(u8 shot)
{
    if (player_shots[shot].flags > 0) {
        player_shots[shot].flags |= -0x8000;
        player_shots[shot].hits |= -0x8000;
        player_shots[shot].radius = 16;
        player_shots[shot].model = 9;
        player_shots[shot].damage = 2;
        player_shots[shot].turn_order = 7;
        player_shots[shot].scale.z = 0x8000;
        player_shots[shot].scale.y = 0x8000;
        player_shots[shot].scale.x = 0x8000;
        angles_to_vector(0x4000 - player.yaw, player.pitch + player.tilt + 3328, 0x190000, &player_shots[shot].speed);
        sound_play_at(9, &player_shots[shot].position);
    } else {
        move_player_shot(shot);
        player_shots[shot].speed.y += 0x10000;
        player_shots[shot].angle.y += 2048;
        player_shots[shot].angle.z += 0x1000;
        if (check_map(&player_shots[shot].position) || player_shots[shot].hit & 0x8080 || player_shots[shot].age > 256) {
            ask_player_shot_blast(&player_shots[shot].position, (s16)player_shots[shot].argument);
            player_shots[shot].flags = 0;
        }
    }
}

void pshot_blast(u8 shot)
{
    s16 step2;
    s32 size;

    if (player_shots[shot].flags > 0) {
        player_shots[shot].flags |= -0x8000;
        player_shots[shot].hits |= -0x7800;
        player_shots[shot].model = 14;
        player_shots[shot].damage = 8;
        player_shots[shot].damage = ((s16)player_shots[shot].argument >> 12) + 8;
        if ((s16)player_shots[shot].argument < 0) {
            player_shots[shot].flags |= 128;
            player_shots[shot].argument &= 0x7FFF;
            player_shots[shot].damage = (player_shots[shot].damage >> 1) + 2;
            player_shots[shot].model = 592;
            player_shots[shot].color = 320;
            player_shots[shot].sprite_angle = random();
        } else if (player_shots[shot].position.y > -0x80000) {
            player_shots[shot].position.y = 0;
            player_shots[shot].model++;
        }
        player_shots[shot].radius = 0;
        player_shots[shot].turn_order = 2;
        player_shots[shot].work[0] = (s16)player_shots[shot].argument >> 7;
        player_shots[shot].work[1] = random();
        player_shots[shot].work[2] = 0;
        sound_play_at(27, &player_shots[shot].position);
    }
    if ((s8)player_shots[shot].argument > 0) {
        if (!player_shots[shot].work[2]) {
            chain_count++;
            player_shots[shot].work[2]++;
        }
        blast_hits++;
    }
    step2 = player_shots[shot].step;
    switch (step2) {
    case 0:
        if ((u16)player_shots[shot].radius < player_shots[shot].work[0])
            player_shots[shot].radius = player_shots[shot].radius + 32;
        else {
            player_shots[shot].step++;
            player_shots[shot].age = 0;
        }
        break;
    case 1:
        if ((s8)player_shots[shot].flags < 0) {
            player_shots[shot].offset.x += (random() - 0x8000) * 32;
            player_shots[shot].offset.y += (random() - 0x8000) * 32;
            player_shots[shot].offset.z += (random() - 0x8000) * 32;
        }
        if (player_shots[shot].age > 8) {
            player_shots[shot].step++;
            player_shots[shot].damage = 2;
            player_shots[shot].age = 0;
        }
        break;
    case 2:
        if ((u16)player_shots[shot].radius >= 17)
            player_shots[shot].radius = player_shots[shot].radius - 16;
        else
            player_shots[shot].flags = 0;
        break;
    }
    size = (u16)player_shots[shot].radius << 12;
    if (frame_count & 1)
        size = slMulFX(0xF800, size);
    player_shots[shot].scale.x = (player_shots[shot].scale.y = (player_shots[shot].scale.z = size));
    player_shots[shot].sprite_scale = size >> 2;
    player_shots[shot].work[1] += 1536;
    if ((s8)player_shots[shot].flags > 0)
        player_shots[shot].angle.y = player_shots[shot].work[1];
    else
        player_shots[shot].sprite_angle += random() & 0x3FFF;
}

void pshot_sword_trail(u8 shot)
{
    s32 *sword_trail_model_now;
    Vector unused;

    sword_trail_model_now = sword_trail_model;
    if (player_shots[shot].flags > 0) {
        player_shots[shot].flags |= -0x8000;
        player_shots[shot].hits = player_shots[shot].hits;
        player_shots[shot].radius = 20;
        player_shots[shot].model = 3;
        *((s32 *)0x25000C) = sword_trail_model_now;
        sword_trail_model_now[3] = 1;
        sword_trail_model_now[4] = sword_trail_attributes;
        player_shots[shot].work[0] = 1;
        player_shots[shot].step = 0;
    }
    if (player_shots[shot].age == 64)
        player_shots[shot].step++;
    if (!player_shots[shot].step) {
        player_shots[shot].work[0]++;
        if (player_shots[shot].work[0] > 32)
            player_shots[shot].work[0] = 32;
    } else if (player_shots[shot].work[0] > 0) {
        player_shots[shot].work[0]--;
        sword_trail_model_now[4] += 12;
    }
    sword_trail_model_now[3] = player_shots[shot].work[0];
    if (!player_shots[shot].work[0])
        free_player_shot(shot);
}

void pshot_jet_flame(u8 shot)
{
    if (player_shots[shot].flags > 0) {
        player_shots[shot].flags |= -32640;
        player_shots[shot].model = 697;
        player_shots[shot].color = 384;
        player_shots[shot].sprite_flags = -0x8000;
        player_shots[shot].offset.x = 0;
        player_shots[shot].offset.y = -0x40000;
        player_shots[shot].sprite_scale = 0x10000;
        player_shots[shot].hidden = 1;
        player_shots[shot].work[0] = 0;
        player_shots[shot].work[1] = 0x1000;
    } else {
        player_shots[shot].position.x = player.position.x;
        player_shots[shot].position.y = player.position.y;
        player_shots[shot].position.z = player.position.z;
        player_shots[shot].hidden = 1;
        if (camera <= 1 && player.form && !player.transforming) {
            player_shots[shot].hidden = 0;
            angles_to_vector(0, player.yaw_turn * 384 + 0x4000, 0xC0000, &player_shots[shot].offset);
            player_shots[shot].offset.x = -(player_shots[shot].offset.x * 2);
            player_shots[shot].offset.z = -0x20000;
        }
        if (player_shots[shot].work[0]) {
            player_shots[shot].step = 1;
            player_shots[shot].age = 1;
            player_shots[shot].model = 683;
            player_shots[shot].frame = 0;
            player_shots[shot].sprite_scale = 0x10000;
            player_shots[shot].work[0] = 0;
        }
        if (!player_shots[shot].step)
            player_shots[shot].frame ^= 1;
        else {
            player_shots[shot].sprite_scale += 0x2000;
            player_shots[shot].sprite_angle += 2048;
            if (!(player_shots[shot].age & 1)) {
                player_shots[shot].frame++;
                if (player_shots[shot].frame > 3) {
                    player_shots[shot].step = 0;
                    player_shots[shot].model = 697;
                    player_shots[shot].frame = 0;
                    player_shots[shot].sprite_scale = 0x10000;
                    player_shots[shot].sprite_angle = 0;
                }
            }
        }
    }
}

void pshot_napalm(u8 shot)
{
    Point value;

    value.x = 0;
    value.y = 0x1000;
    value.z = -0x1000;
    if (player_shots[shot].flags > 0) {
        player_shots[shot].flags |= -0x8000;
        player_shots[shot].hits |= -0x8000;
        player_shots[shot].radius = 24;
        player_shots[shot].model = 1;
        player_shots[shot].damage = 2;
        player_shots[shot].turn_order = 7;
        player_shots[shot].angle.y = (s16)(*((s16 *)((u8 *)(&value) + player_shots[shot].argument * 2)) + 0x4000) - player.yaw;
        player_shots[shot].angle.z = player.pitch + player.tilt;
        angles_to_vector(player_shots[shot].angle.y, player_shots[shot].angle.z, WORK_RAM_LOW, &player_shots[shot].speed);
        player_shots[shot].scale.z = 0x20000;
        player_shots[shot].scale.y = 0x20000;
        player_shots[shot].scale.x = 0x20000;
        sound_play_at(8, &player_shots[shot].position);
    } else {
        move_player_shot(shot);
        if (check_map(&player_shots[shot].position) || player_shots[shot].hit & 0x8080 || player_shots[shot].age > 12) {
            ask_player_shot_blast(&player_shots[shot].position, 0xB000);
            free_player_shot(shot);
        }
    }
}

s32 ask_player_shot_blast(position, argument2)
    Vector *position;
    s16 argument2;
{
    if (shot_blast_count <= 31) {
        shot_blasts[shot_blast_count].x = (u32)position->x >> 16;
        shot_blasts[shot_blast_count].y = (u32)position->y >> 16;
        shot_blasts[shot_blast_count].z = (u32)position->z >> 16;
        shot_blasts[shot_blast_count].argument = argument2;
        shot_blast_count++;
    }
}

s32 make_player_shot_blasts(void)
{
    s16 i;
    Vector place;

    if (shot_blast_count) {
        for (i = 0; i < shot_blast_count; i++) {
            place.x = shot_blasts[i].x * 0x10000;
            place.y = shot_blasts[i].y * 0x10000;
            place.z = shot_blasts[i].z * 0x10000;
            new_player_shot(5, &place, shot_blasts[i].argument, 0);
        }
        shot_blast_count = 0;
    }
}

void clear_player_shot(s8 number)
{
    s8 n;

    for (n = number; n >= 0; n = player_shots[n].after) {
        player_shots[n].hit = 0;
        player_shots[n].matrix_flags = 0;
        player_shots[n].hits = 0;
        player_shots[n].radius = 0;
        player_shots[n].speed.x = 0;
        player_shots[n].speed.y = 0;
        player_shots[n].speed.z = 0;
        player_shots[n].offset.x = 0;
        player_shots[n].offset.y = 0;
        player_shots[n].offset.z = 0;
        player_shots[n].angle.x = (player_shots[n].angle.y = (player_shots[n].angle.z = 0));
        player_shots[n].scale.x = (player_shots[n].scale.y = (player_shots[n].scale.z = 0x10000));
        player_shots[n].sprite_scale = 0x8280;
        player_shots[n].turn_order = 0;
        player_shots[n].parent = 0;
        player_shots[n].model = 0;
        player_shots[n].frame = 0;
        player_shots[n].sprite_flags = 0;
        player_shots[n].color = 0;
        player_shots[n].sprite_angle = 0;
        player_shots[n].step = 0;
        player_shots[n].damage = 0;
        player_shots[n].age = 0;
        player_shots[n].swing_frames = 0;
        player_shots[n].hidden = 0;
        player_shots[n].work[0] = (player_shots[n].work[1] = (player_shots[n].work[2] = (player_shots[n].work[3] = 0)));
        player_shots[n].work[4] = (player_shots[n].work[5] = (player_shots[n].target = (player_shots[n].more_work[0] = 0)));
        player_shots[n].more_work[1] = (player_shots[n].more_work[2] = (player_shots[n].more_work[3] = (player_shots[n].more_work[4] = 0)));
        player_shots[n].more_work[5] = (player_shots[n].more_work[6] = 0);
    }
}

s32 new_player_shot_from(u8 kind2, Vector *position2, u16 argument2, u8 the_end, u8 how_many, u8 *first_free, u8 *how_many_free)
{
    u8 at, first, before, i, n;
    s32 flags;

    if (!how_many)
        how_many = player_shot_parts[kind2];
    if (how_many > *how_many_free)
        return -1;
    flags = (how_many > 1) ? (7) : (3);
    before = 255;
    i = 0;
    *how_many_free -= how_many;
    at = *first_free;
    if (!the_end)
        *first_free += how_many;
    else
        at += *how_many_free;
    first = free_player_shots[at];
    while (i < how_many) {
        n = free_player_shots[at++];
        player_shots[n].flags = flags;
        player_shots[n].kind = kind2;
        player_shots[n].position.x = position2->x;
        player_shots[n].position.y = position2->y;
        player_shots[n].position.z = position2->z;
        player_shots[n].parts = how_many;
        player_shots[n].root = first;
        player_shots[n].before = before;
        player_shots[n].after = free_player_shots[at];
        player_shots[n].index = i++;
        player_shots[n].argument = argument2;
        flags &= 0xFFFD;
        before = n;
    }
    player_shots[n].after = -1;
    clear_player_shot((s8)first);
    return first;
}

s32 new_player_shot(kind, position, argument, the_end)
    u8 kind;
    Vector *position;
    u16 argument;
    u8 the_end;
{
    new_player_shot_from(kind, position, argument, the_end, 0, free_player_shot_list, free_player_shot_count);
}

void new_player_effect(u8 which, Vector *place, u16 amount, u8 mode)
{
    new_player_shot_from(which, place, amount, mode, 0, free_player_effect_list, free_player_effect_count);
}

s32 new_player_shot_old(u8 kind2, Vector *position2, u16 argument2, u8 the_end)
{
    s32 root, flags, before;
    u8 i, at, shot;

    if (player_shot_parts[kind2] > free_player_shot_count[0])
        return -1;
    flags = (player_shot_parts[kind2] > 1) ? (7) : (3);
    before = 255;
    i = 0;
    if (!the_end)
        at = 0;
    else
        at = free_player_shot_count[0] - player_shot_parts[kind2];
    root = free_player_shots[at];
    while (i < player_shot_parts[kind2]) {
        shot = free_player_shots[at++];
        player_shots[shot].flags = flags;
        player_shots[shot].hit = 0;
        player_shots[shot].matrix_flags = 0;
        player_shots[shot].hits = 0;
        player_shots[shot].kind = kind2;
        player_shots[shot].radius = 0;
        player_shots[shot].position.x = position2->x;
        player_shots[shot].position.y = position2->y;
        player_shots[shot].position.z = position2->z;
        player_shots[shot].speed.x = 0;
        player_shots[shot].speed.y = 0;
        player_shots[shot].speed.z = 0;
        player_shots[shot].offset.x = 0;
        player_shots[shot].offset.y = 0;
        player_shots[shot].offset.z = 0;
        player_shots[shot].angle.x = (player_shots[shot].angle.y = (player_shots[shot].angle.z = 0));
        player_shots[shot].scale.z = 0x10000;
        player_shots[shot].scale.y = 0x10000;
        player_shots[shot].scale.x = 0x10000;
        player_shots[shot].sprite_scale = 0x8280;
        player_shots[shot].turn_order = 0;
        player_shots[shot].parts = player_shot_parts[kind2];
        player_shots[shot].root = root;
        player_shots[shot].before = before;
        player_shots[shot].after = free_player_shots[at];
        player_shots[shot].index = i++;
        player_shots[shot].parent = 0;
        player_shots[shot].model = 0;
        player_shots[shot].frame = 0;
        player_shots[shot].sprite_flags = 0;
        player_shots[shot].color = 0;
        player_shots[shot].sprite_angle = 0;
        player_shots[shot].step = 0;
        player_shots[shot].damage = 0;
        player_shots[shot].argument = argument2;
        player_shots[shot].age = 0;
        player_shots[shot].swing_frames = 0;
        player_shots[shot].hidden = 0;
        player_shots[shot].work[0] = (player_shots[shot].work[1] = (player_shots[shot].work[2] = (player_shots[shot].work[3] = 0)));
        player_shots[shot].work[4] = (player_shots[shot].work[5] = (player_shots[shot].target = (player_shots[shot].more_work[0] = 0)));
        player_shots[shot].more_work[1] = (player_shots[shot].more_work[2] = (player_shots[shot].more_work[3] = (player_shots[shot].more_work[4] = 0)));
        player_shots[shot].more_work[5] = (player_shots[shot].more_work[6] = 0);
        flags &= 0xFFFD;
        before = shot;
    }
    player_shots[shot].after = -1;
    free_player_shot_count[0] -= player_shot_parts[kind2];
    if (!the_end && free_player_shot_count[0])
        for (shot = 0; shot < free_player_shot_count[0]; shot++)
            free_player_shots[shot] = free_player_shots[at++];
    return root;
}

s32 free_player_shot(number)
    s32 number;
{
    do {
        player_shots[number].flags = 0;
        number = player_shots[number].after;
    } while (number >= 0);
}

void free_all_player_shots(void)
{
    u8 i;

    for (i = 0; i < 48; i++)
        player_shots[i].flags = 0;
    i = 0;
    free_player_shot_list[0] = i;
    free_player_shot_count[0] = 40;
    for (; i < 40; i++)
        free_player_shots[i] = i;
    free_player_effect_list[0] = i;
    free_player_effect_count[0] = 40;
    for (; i < 48; i++)
        free_player_shots[i] = i;
}

s32 new_player_shot_parts(u8 kind, Vector *position, u16 argument, u8 how_many)
{
    new_player_shot_from(kind, position, argument, 0, how_many, free_player_shot_list, free_player_shot_count);
}

s32 add_player_shot_parts(number, how_many)
    u8 number;
    s8 how_many;
{
    s32 new, i, last;
    u8 parts, index;

    if (how_many <= 0)
        return -1;
    new = new_player_shot_parts((u8)player_shots[number].kind, &player_shots[number].position, (u16)player_shots[number].argument, (u8)how_many);
    if (new < 0)
        return -1;
    parts = player_shots[number].parts + how_many;
    i = number;
    do {
        last = i;
        player_shots[i].parts = parts;
        i = player_shots[i].after;
    } while (i >= 0);
    player_shots[last].after = new;
    player_shots[new].before = last;
    player_shots[new].flags &= ~2;
    index = player_shots[last].index + 1;
    i = new;
    do {
        player_shots[i].parts = parts;
        player_shots[i].root = number;
        player_shots[i].index = index++;
        i = player_shots[i].after;
    } while (i >= 0);
    return (s8)new;
}
