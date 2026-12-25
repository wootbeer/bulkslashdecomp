/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Player player;
extern PlayerShot player_shots[48];
extern s16 button_a;
extern s16 button_b;
extern u16 camera;
extern s32 data_0605C978;
extern s32 data_0605C9DC;
extern s32 data_0605EF48;
extern s16 frame_count;
extern s16 navigator;
extern u16 pad_new;
extern u16 pad_now[];
extern s16 paused;
extern s16 player_energy;
extern s32 score;
extern s16 stage;
extern s16 stage_result;
extern s32 angles_to_vector();
extern s32 check_map();
extern s32 collide_player_with_map();
extern s32 free_all_player_shots();
extern s32 free_sparks_all();
extern s32 get_ground_type();
extern s32 get_map_height();
extern s32 new_player_effect();
extern s32 new_player_shot();
extern void player_accelerate();
extern s32 player_animation_step();
extern void player_bounce();
extern s32 player_die_task();
extern void player_face_boss();
extern s32 player_fly();
extern void player_picture_step();
extern s32 player_say_line();
extern void player_shoot();
extern s32 player_speed_burst();
extern s32 player_sword_task();
extern s32 player_transform();
extern s32 player_walk();
extern void read_stick();
extern void rotate_by_yaw();
extern void set_player_animation();
extern s32 sound_play_at();
extern s32 start_color_fade();
void player_task(void){
    Vector move, to, old, away;
    s16 side = 0;
    s16 ahead = 0;
    s16 busy, n, m, turn;
    s32 floor, sky;

    read_stick(&side, &ahead);
    player.charge_ended = 0;
    if (!player.destroyed) {
        if (!camera && !(frame_count & 15) && !stage_result && player_energy <= 681)
            sound_play_at(13, &player.position);
        player_bounce(&player.position, &player.push);
        if (player.energy_change) {
            if (player.energy_change > 0) {
                player_energy += player.energy_change;
                if (player_energy > 0x1000)
                    player_energy = 0x1000;
                player.blink = -64;
                if (!stage_result)
                    player_say_line(10, 0);
            } else if (!player.blink) {
                player_energy += player.energy_change;
                if (player_energy < 0) {
                    player_energy = 0;
                    free_all_player_shots();
                    free_sparks_all();
                    player.sword_shot = -1;
                    player.jet_flame_shot = -1;
                    player.destroyed = 1;
                    player.state = 4;
                    player.next_form = player.form;
                    player.form = 0;
                    player.transforming = 0;
                    player.unknown_9C = player.sword_frames = 0;
                } else {
                    player.blink = -16;
                    m = player.energy_change;
                    n = 0;
                    if (!(player.hit & 128))
                        m += 128;
                    if (m <= -128)
                        n++;
                    if (m <= -256)
                        n++;
                    n |= (player.damage_type & 255) << 8;
                    player_say_line(5, n);
                }
                if (!player.unknown_96)
                    player.unknown_96 = 16;
                player.charge_ended = -1;
                sound_play_at(12, &player.position);
            }
            player.energy_change = 0;
        }
    }
    if (player.sword_shot < 0)
        player.sword_shot = new_player_shot(15, &player.position, 0, 0);
    if (player.weapon_wanted) {
        player.weapon = player.weapon_wanted - 1;
        if (player.weapon > 3)
            player.weapon = 0;
        player.weapon_wanted = 0;
        player.shooting_frames = 0;
        if (player.weapon) {
            player.weapon_energy = 1920;
            player_say_line(10, player.weapon);
        } else
            player.weapon_energy = 0;
    }
    if (player.points) {
        score += player.points;
        player.points = 0;
    }
    if (data_0605C9DC) {
        score += data_0605C9DC;
        data_0605C9DC = 0;
    }
    if ((u32)score > 0xF423F)
        score = 0xF423F;
    if (player.hit & 0x8080)
        player.hit &= 0x7F7F;
    to.x = player.position.x;
    to.y = player.position.y;
    to.z = player.position.z;
    if (player.transforming <= 0) {
        player_face_boss();
        if (!player.form) {
            busy = 0;
            switch (player.state) {
            case 0:
                busy = player_walk(side, ahead);
                break;
            case 1:
            case 2:
                busy = player_sword_task(side, ahead);
                break;
            case 4:
                busy = player_die_task(side, ahead);
                break;
            }
        } else {
            s16 pitch;
            s32 lag;

            busy = 1;
            m = player.yaw_turn;
            if (!side && m)
                {
                    if (m < 0)
                        m++;
                    else
                        m--;
                }
            m = side * 4 + m;
            if (m > 24)
                m = 24;
            else if (m < -24)
                m = -24;
            if (player.flight_lag > 2048)
                lag = (s16)(m * 10) + m * 24;
            else
                lag = (s16)(m * player.flight_lag * 3 >> 11) + m * 24;
            turn = -lag;
            player.yaw -= turn;
            player.unknown_D8[2] = turn;
            player.yaw_turn = m;
            pitch = player.pitch_turn;
            if (!ahead && pitch)
                {
                    if (pitch < 0)
                        pitch++;
                    else
                        pitch--;
                }
            pitch = ahead * 4 + pitch;
            if (pitch > 24)
                pitch = 24;
            else if (pitch < -24)
                pitch = -24;
            turn = (player.flight_lag > 2048 ? (s16)(pitch * 8) : (s16)(pitch * player.flight_lag >> 8));
            player.pitch -= (turn += pitch * 8);
            player.pitch_turn = pitch;
            if (player.pitch >= 0) {
                if (player.pitch > 0x3800)
                    player.pitch = 0x3800;
            } else if (player.pitch < -0x3800)
                player.pitch = -0x3800;
            if (m > 0)
                m = -m;
            m = (m + pitch) * 0x4000 >> 16;
            if (m < -8)
                m = -8;
            if (m > 8)
                m = 8;
            player.frame = m;
            player_fly(&to);
        }
        if (!player.state) {
            player_shoot();
            if (!(u16)(pad_new & button_a) || (!player.form && player.position.y > -0x120000 && (u8)get_ground_type(&player.position) == 192)) {
                busy = player_transform();
                player.charge_ended = 1;
                if ((u16)(pad_new & button_a))
                    player_say_line(13, 0);
            }
        }
    } else {
        player_face_boss();
        if ((player.transforming += 16) <= 255) {
            player.camera_height += player.next_form;
            player.pitch -= player.unknown_D8[0];
            player.yaw_turn += player.unknown_D8[1];
            player.yaw -= player.unknown_D8[2];
            player.unknown_D8[2] += player.unknown_D8[3];
            player.unknown_D8[4] += player.unknown_D8[5];
        } else {
            player.transforming = 0;
            player.charge = 0;
            if (player.form) {
                player.unknown_D8[6] = 1024;
                player.jump = 0;
                player.unknown_60 = 0;
                player.wanted_speed.y = data_0605EF48;
                player.speed.y = 0;
                player.pitch = player.tilt = 0;
                player.yaw_turn = 0;
                player.on_ground = 0;
                player.camera_height = 0x2000;
                player.unknown_D8[7] = player.unknown_D8[8] = 0;
                player.form = 0;
                set_player_animation(0, 0);
            } else {
                player.wanted_speed.y = 0;
                player.pitch_turn = 0;
                player.yaw_turn = 0;
                player.flight_lag = 0;
                player.unknown_CE = player.unknown_CF = 0;
                player.form = 1;
                set_player_animation(16, 0);
            }
            player.speed_shown = 0;
            player.next_form = 0;
        }
        player.charge_ended = -1;
        player.boss_turn_frames = 0;
        busy = 0;
    }
    if (!paused) {
        if (!camera) {
            to.x += player.push.x;
            player.push.x = 0;
            to.y += player.push.y;
            player.push.y = 0;
            to.z += player.push.z;
            player.push.z = 0;
            if (!player.form || player.transforming) {
                if (!player.transforming) {
                    rotate_by_yaw(&player.unknown_38, &move);
                    if (player.in_air) {
                        to.x += move.x;
                        to.z += move.z;
                    } else if (!player.jump) {
                        player.wanted_speed.x = move.x;
                        player.wanted_speed.z = move.z;
                    }
                }
                player_accelerate();
                if (!data_0605C978 && player.kick_back) {
                    angles_to_vector(0x4000 - player.yaw, player.pitch + player.tilt, player.kick_back, &away);
                    to.x += away.x;
                    to.y += away.y;
                    to.z += away.z;
                    floor = player.acceleration;
                    if (player.in_air)
                        floor >>= 1;
                    if (player.kick_back > 0) {
                        player.kick_back -= floor;
                        if (player.kick_back < 0)
                            player.kick_back = 0;
                    } else {
                        player.kick_back += floor;
                        if (player.kick_back > 0)
                            player.kick_back = 0;
                    }
                }
                if (player.transforming > 0)
                    floor = player.unknown_D8[4] * 0x10000;
                else
                    floor = -0x100000;
            } else
                floor = -0x200000;
            to.x += player.speed.x;
            old.x = to.x;
            to.y += player.speed.y;
            old.y = to.y;
            to.z += player.speed.z;
            old.z = to.z;
            if (stage != 3) {
                sky = -0x6000000;
                if (to.y > floor)
                    to.y = floor;
            } else {
                if (to.y < -0xA000000)
                    to.y = -0xA000000;
                if (to.y > floor + 256)
                    to.y = floor + 256;
                sky = -0x8000000;
                if (to.y > -0x400000)
                    to.y -= to.y + 0x400000 >> 2;
                if (player.in_air)
                    player.wanted_speed.y = 0x80000;
                else
                    player.wanted_speed.y = 0;
            }
            if (to.y < sky)
                to.y -= to.y - sky >> 3;
        } else {
            old.x = to.x;
            old.y = to.y;
            old.z = to.z;
        }
    } else {
        old.x = to.x;
        old.y = to.y;
        old.z = to.z;
    }
    away.y = collide_player_with_map(&player.position, &to);
    if (to.x > 0x38000000)
        to.x = 0x38000000;
    if (to.x <= 0x7FFFFFF)
        to.x = 0x8000000;
    if (to.z > 0x38000000)
        to.z = 0x38000000;
    if (to.z <= 0x7FFFFFF)
        to.z = 0x8000000;
    move.x = old.x - player.position.x;
    move.y = old.y - player.position.y;
    move.z = old.z - player.position.z;
    player.position.x = to.x;
    player.position.y = to.y;
    player.position.z = to.z;
    if (!player.transforming && player.form)
        player_speed_burst(&old, &move, &to);
    to.y += 0x108000;
    if (!player.form) {
        n = player.on_ground;
        player.on_ground = (to.y <= 0 ? (u32)away.y >> 31 : 1);
        if (player.on_ground)
            player.unknown_D0 = 12;
        else if (player.speed.y > 0 && player.unknown_D0) {
            to.y += 0x100000;
            if (check_map(&to)) {
                player.unknown_D0--;
                player.on_ground = n;
            } else
                player.unknown_D0 = 0;
            to.y -= 0x100000;
        } else
            player.unknown_D0 = 0;
        if (player.on_ground) {
            if (!n && !player.transforming) {
                turn = new_player_effect(12, &player.position, 1, 0);
                if (turn >= 0) {
                    n = (player.speed.y >> 1) >> 16;
                    player_shots[turn].position.y += 0x80000;
                    player_shots[turn].angle.x = 0x4000;
                    player_shots[turn].work[0] = 24;
                    player_shots[turn].work[1] = n;
                    player_shots[turn].work[2] = 24;
                    player_shots[turn].work[3] = n;
                    player_shots[turn].work[4] = 24;
                    player_shots[turn].work[5] = -2;
                    player_shots[turn].age = 0xFFF4;
                }
            }
            player.speed.y = 0;
            player.unknown_D8[6] = 4;
            player.jump = 0;
        } else if (away.y > 0)
            player.speed.y = 0x8000;
    } else {
        player.on_ground = 0;
        player.unknown_D0 = 0;
        if (player.transforming <= 0)
            {
                floor = player.position.y + 0x7000000;
                player.camera_height = floor >> 14;
            }
    }
    if (player.on_ground)
        player.in_air = 0;
    else {
        n = 1;
        if (!data_0605C978) {
            s32 top;
            s32 low;

            m = get_map_height(&to);
            if (!m)
                n = 0;
            top = (u32)(m & 0x7F00) >> 4;
            low = m & 127;
            low <<= 4;
            m = -(top + low) + ((u32)-to.y >> 16);
            if ((u16)m > 192)
                n = 0;
            if (m < 0)
                player.on_ground = 1;
        }
        player.in_air = n;
    }
    if (!busy && (n = player_animation_step()) < 0) {
        n = player.unknown_BE;
        set_player_animation(0, 0);
        if (n) {
            player.held_picture = n;
            player.held_frames = 3;
        }
    }
    player_picture_step();
    if (player.blink) {
        if (player.blink < 0) {
            player.blink++;
            player.hidden = 0;
            if (player.blink & 1)
                floor = 2304;
            else
                floor = 512;
            start_color_fade(1, floor, 0x1200, 256, 0, 0);
        } else
            {
            player.blink--;
            player.hidden = player.blink & 1;
        }
    }
    player.charge++;
    if (navigator == 6)
        player.charge++;
    if (player.charge > 111)
        player.charge = 96;
    if (player.charge && !(u16)(pad_now[0] & button_b))
        player.charge = 0;
    if (player.charge_ended) {
        player.charge = 0;
        player.homing_shots = 0;
    }
    player.unknown_9C++;
}

