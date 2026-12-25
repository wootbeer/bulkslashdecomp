/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Object objects[112];
extern Player player;
extern Spark sparks[124];
extern u8 WORK_RAM_LOW[];
extern u8 bezier_points[];
extern s32 sword_trail_model[];
extern s32 angles_to_direction();
extern s32 angles_to_vector();
extern void choose_bezier_targets();
extern s32 free_spark();
extern s32 interpolate();
extern void make_bezier_points();
extern s32 new_player_shot();
extern s32 new_spark();
extern void rotate_by_player();
extern s32 slDivFX();
extern s32 slMulFX();
extern s32 sound_play_at();
extern PlayerShotAxes player_shots[48];
void pshot_sword(s8 n)
{
    s16 swings[5][5] = { { 48, 0, 682, 384, 0 }, { 32, 16, 656, 416, 1 }, { 32, 16, 640, 0, 1 }, { 0, 0, 0, 0, 1 }, { 0, 0, 0, 0, 1 } };
    s16 poses[4][3] = { { -0x1000, 0x5000, 0x2000 }, { -2048, -0x2000, 0x2000 }, { 0x3000, 0x2000, 0x2000 }, { -0x2000, 0x2000, 0 } };
    Vector d, old;
    s32 i, j, v, last, k, m, pose;
    s32 *trail = sword_trail_model;

    if (player_shots[n].flags > 0) {
        player_shots[n].flags |= -32640;
        player_shots[n].hits |= -0x8000;
        player_shots[n].sprite_flags = -0x8000;
        player_shots[n].turn_order = 7;
        player_shots[n].sprite_scale = 0x20000;
        player_shots[n].hidden = 1;
        player_shots[n].swing_frames = 0xFFFF;
        player_shots[n].more_work[0] = -1;
        player_shots[n].more_work[1] = -1;
        *(s32 *)0x25000C = trail;
        v = 0x800000;
        while ((n = player_shots[n].after) >= 0) {
            player_shots[n].radius = 32;
            player_shots[n].hidden = 1;
            player_shots[n].matrix_flags |= -0x8000;
            player_shots[n].speed[0] = v;
            v += 0x800000;
        }
    } else {
        i = player_shots[n].more_work[1];
        if (player_shots[n].more_work[6] == 2 && player_shots[n].more_work[5]) {
            if (i < 0) {
                player_shots[n].more_work[1] = new_player_shot(2, player_shots[n].position, 0, 0);
                player_shots[n].more_work[2] = 0;
            }
            if (!(player_shots[n].age & 1))
                sound_play_at(7, player_shots[n].position);
        } else if (i >= 0) {
            player_shots[i].step = 1;
            player_shots[n].more_work[1] = -1;
        }
        if (!player_shots[n].more_work[5])
            player_shots[n].more_work[2] = -1;
        player_shots[n].more_work[5] = 0;
        if (!player_shots[n].swing_frames) {
            i = player_shots[n].step;
            player_shots[n].radius = swings[i][0];
            player_shots[n].damage = swings[i][1];
            player_shots[n].model = swings[i][2];
            player_shots[n].color = swings[i][3];
            player_shots[n].hidden = swings[i][4];
            player_shots[n].frame = 0;
            player_shots[n].offset[0] = 0;
        }
        switch (player_shots[n].step) {
        case 0:
            if (!player_shots[n].swing_frames) {
                player_shots[n].speed[1] = -0x140000;
                player_shots[n].speed[2] = 0x200000;
                if (player.form) {
                    v = slMulFX(player.frame * 0x10000, 0x28000);
                    angles_to_vector(0, player.yaw_turn * 384 + 0x4000, v, player_shots[n].offset);
                    player_shots[n].offset[1] = -player_shots[n].offset[1];
                } else
                    player_shots[n].offset[1] = -0x180000;
                player_shots[n].offset[2] = 0x20000;
                player_shots[n].sprite_angle += 0x1000;
            } else {
                if (!(player_shots[n].swing_frames & 1))
                    player_shots[n].swing_frames = 0xFFFF;
                player_shots[n].frame = 1;
            }
            break;
        case 1:
            if (!player_shots[n].swing_frames) {
                player_shots[n].speed[1] = -0x100000;
                player_shots[n].speed[2] = 0;
                i = player_shots[n].after;
                player_shots[i].matrix_flags = (player_shots[i].matrix_flags & -129) | -0x8000;
                player_shots[i].hits &= 0x7F7F;
                player_shots[i].turn_order = 10;
                player_shots[i].parent = 0;
                j = 1;
                while ((i = player_shots[i].after) >= 0) {
                    player_shots[i].matrix_flags &= 0x7F7F;
                    player_shots[i].hits |= -0x8000;
                    player_shots[i].damage = 16;
                    player_shots[i].radius = j * 8 + 24;
                    player_shots[i].position[0] = 0x300000;
                    player_shots[i].position[1] = player_shots[i].position[2] = 0;
                    player_shots[i].parent = j;
                    j++;
                }
                i = player_shots[n].after;
                i = player_shots[i].after;
                player_shots[i].position[0] = 0x180000;
                if (!player_shots[n].work[1]) {
                    if (player_shots[n].more_work[0] < 0)
                        player_shots[n].more_work[0] = new_spark(2, player_shots[n].position, 0, 0);
                    i = player_shots[n].more_work[0];
                    if (i >= 0) {
                        sparks[i].argument = n;
                        sparks[i].flags &= 3;
                    }
                }
                player_shots[n].work[0] = 0;
            }
            if (player_shots[n].swing_frames > 11) {
                player_shots[n].swing_frames = 0xFFFF;
                player_shots[n].damage = 0;
                player_shots[n].step = 4;
            }
            player_shots[n].speed[2] += 0x70000;
            v = slDivFX(0xA0000, player_shots[n].swing_frames * 0x10000);
            i = player_shots[n].after;
            j = player_shots[n].work[1];
            player_shots[i].angle[1] = interpolate(poses[j][0], poses[j + 1][0], v);
            player_shots[i].angle[2] = interpolate(poses[j][1], poses[j + 1][1], v);
            player_shots[i].angle[0] = interpolate(poses[j][2], poses[j + 1][2], v);
            player_shots[n].angle[1] = 0x4000 - player.yaw;
            player_shots[i].position[0] = player.position.x;
            player_shots[i].position[1] = player.position.y - 0x80000;
            player_shots[i].position[2] = player.position.z;
            break;
        case 2:
            if (!player_shots[n].swing_frames) {
                player_shots[n].speed[1] = -0x180000;
                player_shots[n].speed[2] = 0x100000;
            } else if (player_shots[n].swing_frames > 9)
                player_shots[n].swing_frames = 0xFFFF;
            break;
        }
        if (player_shots[n].step != 1) {
            player_shots[n].work[0] = 0;
            i = player_shots[n].more_work[0];
            if (i >= 0) {
                sparks[i].angle.x = 1;
                if (sparks[i].flags & 16) {
                    free_spark(i);
                    player_shots[n].more_work[0] = -1;
                }
            }
            i = n;
            while ((i = player_shots[i].after) >= 0) {
                player_shots[i].matrix_flags |= -0x8000;
                player_shots[i].hits &= 0x7FFF;
                player_shots[i].turn_order = 0;
            }
            if (!player_shots[n].more_work[5]) {
                i = player_shots[n].after;
                player_shots[i].hits |= -0x8000;
                player_shots[i].radius = 64;
                d.x = 0;
                d.y = -0x200000;
                d.z = 0x300000;
                rotate_by_player(&d, player_shots[i].position);
                player_shots[i].position[0] += player.position.x;
                player_shots[i].position[1] += player.position.y;
                player_shots[i].position[2] += player.position.z;
            }
        }
        player_shots[n].work[0] = 0;
        i = n;
        for (j = 0; j <= 1; j++) {
            player_shots[n].work[0] |= player_shots[i].hit;
            player_shots[i].hit &= 0x7F7F;
            i = player_shots[i].after;
        }
        player_shots[n].work[0] &= -0x8000;
        if ((s16)player_shots[n].swing_frames < 0) {
            player_shots[n].hidden = 1;
            player_shots[n].damage = 0;
            player_shots[n].radius = swings[0][0];
            player_shots[n].speed[1] = -0x140000;
            player_shots[n].speed[2] = 0x200000;
            player_shots[n].step = 4;
        } else if ((s16)player_shots[n].swing_frames >= 0)
            player_shots[n].swing_frames++;
        rotate_by_player(player_shots[n].speed, player_shots[n].position);
        player_shots[n].position[0] += player.position.x;
        player_shots[n].position[1] += player.position.y;
        player_shots[n].position[2] += player.position.z;
        if (player_shots[n].more_work[6] == 2 && player_shots[n].more_work[2] >= 0) {
            if (!player_shots[n].more_work[2])
{
                i = player_shots[n].after;
                do {
                    player_shots[i].work[0] = -1;
                    player_shots[i].position[0] = player_shots[n].position[0];
                    player_shots[i].position[1] = player_shots[n].position[1];
                    player_shots[i].position[2] = player_shots[n].position[2];
                    i = player_shots[i].after;
                } while (i >= 0);
            }
            if (!(player_shots[n].more_work[2] & 7))
                choose_bezier_targets(n);
            old.x = player_shots[n].position[0];
            old.y = player_shots[n].position[1];
            old.z = player_shots[n].position[2];
            angles_to_vector(-player.yaw + 0x4000, player.pitch + player.tilt, 0x100000, player_shots[n].position);
            player_shots[n].position[0] += player.position.x;
            player_shots[n].position[1] += player.position.y;
            player_shots[n].position[2] += player.position.z;
            angles_to_direction(0x4000 - player.yaw, player.pitch + player.tilt, &d);
            i = n;
            if (player_shots[i].after >= 0)
                do {
                    i = player_shots[i].after;
                } while (player_shots[i].after >= 0);
            last = -1;
            for (k = 0; k <= 3; k++) {
                j = player_shots[i].work[0];
                if (j >= 0 && objects[j].flags & 1 && objects[j].hit_by < 0 && objects[j].life > 0) {
                    for (m = 0; m <= 2; m++) {
                        v = objects[j].matrix.m[3][m] - player_shots[i].position[m];
                        v >>= 2;
                        if (abs(v) > 0x400000)
                            {
                                if (v >= 0)
                                    v = 0x400000;
                                else
                                    v = -0x400000;
                            }
                        player_shots[i].position[m] = v + player_shots[i].position[m];
                    }
                } else {
                    player_shots[i].work[0] = -1;
                    for (m = 0; m <= 2; m++) {
                        v = slMulFX(player_shots[i].speed[0], (&d.x)[m]) + player_shots[n].position[m];
                        if (last >= 0)
                            v += (player_shots[last].position[m] - v) >> 1;
                        v -= player_shots[i].position[m];
                        v >>= 2;
                        if (abs(v) > 0x400000)
                            {
                                if (v >= 0)
                                    v = 0x400000;
                                else
                                    v = -0x400000;
                            }
                        player_shots[i].position[m] = v + player_shots[i].position[m];
                    }
                }
                last = i;
                i = player_shots[i].before;
            }
            make_bezier_points(n, bezier_points);
            i = player_shots[n].more_work[1];
            if (i >= 0)
                player_shots[i].hidden = 0;
            player_shots[n].position[0] = old.x;
            player_shots[n].position[1] = old.y;
            player_shots[n].position[2] = old.z;
        }
        player_shots[n].more_work[2]++;
        if (player_shots[n].more_work[2] == 512)
            player_shots[n].more_work[2] = 256;
    }
}

