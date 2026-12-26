/* Player */
#include "stage.h"

typedef struct { s16 f0; u8 pad0[14]; } Of_button_down_2;
typedef struct { u16 f0; u8 pad0[6]; } Of_player_animations;
typedef struct { void *models; u16 frames, sound; } Animation;
typedef struct { s32 picture; u16 count; s16 size, address; } PlayerPicture;
typedef struct { u16 picture, unknown_2, color, unknown_6, unknown_8; } SpriteLook;
typedef struct { FIXED x, y, z, scale; } SpritePlace;
extern Player player;
extern PlayerWarp player_warp;
extern u8 player_shadow_places[], free_player_shot_count[], VDP1_VRAM[], view_matrix[], player_panel_texts[];
extern s32 player_speed, player_fall_speed, player_picture_colors;
extern s16 stage, button_c, button_plane_turn_right, button_plane_turn_left, button_up_2, button_robot_left, button_robot_right[], button_b;
extern s16 navigator, stage_end_asked, stage_result, button_robot_turn_right, button_robot_turn_left, second_battle, target, frame_count;
extern s16 item_weapon;
extern PlayerShot player_shots[48];
extern u16 pad_new, pad_now[], camera_asked, pad_before, camera;
extern Of_button_down_2 button_down_2[];
extern Camera cameras[4];
extern Of_player_animations player_animations[];
extern Target targets[16];
extern Animation player_animation_models[];
extern PlayerPicture player_pictures[];
extern SpriteLook player_look[], player_look_2[];
extern s32 slAtan(), slSquart(), new_player_effect(), new_spark(), angles_to_vector(), slMulFX(), slSquartFX(), sound_play_at(), angles_between();
extern s32 new_player_shot(), random(), slCos(), slSin(), draw_model_tree(), slCheckOnScreen(), slConvert3Dto2D(), slDispSprite(), slPopMatrix();
extern s32 slPushMatrix(), slPutSprite(), clear_gauge(), draw_gauge(), slDivFX(), text_locate();
extern void memcpy(), set_player_animation(), slLoadMatrix(), slRotY(), slRotZ(), slScale(), slTranslate(), slPrint();

void direction_to_angles(Vector *x_y_z, s16 *two_angles)
{
    s32 y2;

    *two_angles = slAtan(x_y_z->x, x_y_z->z);
    y2 = x_y_z->y;
    two_angles[1] = -slAtan(slSquart((s16)((u32)x_y_z->x >> 16) * (s16)((u32)x_y_z->x >> 16) + (s16)((u32)x_y_z->z >> 16) * (s16)((u32)x_y_z->z >> 16)) * 0x10000, y2);
}

void init_player(void)
{
    s16 values[7][4];

    memcpy(values, player_shadow_places, 56);
    player.flags = -0x7FFF;
    player.position.z = (player.hit = (player.unknown_04 = (player.unknown_06 = 0)));
    player.position.y = 0;
    player.position.x = 0;
    player.old_position.z = 0;
    player.old_position.y = 0;
    player.old_position.x = 0;
    player.pitch = (player.yaw = (player.roll = (player.tilt = 0)));
    player.unknown_60 = 0;
    player.radius = 0;
    player.camera_height = 0;
    player.form = 0;
    player.on_ground = (player.in_air = 0);
    player.state = 0;
    player.unknown_9C = (player.sword_frames = (player.weapon_energy = 0));
    player.charge = (player.charge_ended = 0);
    player.transforming = 0;
    player.wanted_speed.z = (player.unknown_A6 = 0);
    player.wanted_speed.y = 0;
    player.wanted_speed.x = 0;
    player.unknown_38.y = (player.unknown_38.z = 0);
    player.unknown_38.x = 0;
    player.speed.z = 0;
    player.speed.y = 0;
    player.speed.x = 0;
    player.push.x = (player.push.y = (player.push.z = 0));
    player.unknown_50 = (player.unknown_54 = (player.kick_back = 0));
    player.position.x = values[stage][0] * 0x10000;
    player.position.y = values[stage][1] * 0x10000;
    player.position.z = values[stage][2] * 0x10000;
    player.yaw = values[stage][3];
    player.pitch_turn = (player.yaw_turn = 0);
    player.acceleration = 0;
    player.speed_shown = (player.throttle = 0);
    player.unknown_6C = 0;
    player.sword_shot = 0;
    player.points = 0;
    player.energy_change = (player.unknown_96 = 0);
    player.blink = (player.hidden = (player.hit_flash = 0));
    player.homing_shots = 0;
    player.model = (player.unknown_BE = (player.held_picture = (player.held_frames = 0)));
    player.unknown_BC = 0x4000;
    player.wanted_speed.y = player_fall_speed;
    player.acceleration = player_speed;
    if (!player.acceleration)
        player.acceleration = 0x8000;
    player.radius = 16;
    player.camera_height = 0x2000;
    player.unknown_D8[6] = 4;
    player.throttle = 0x80000;
    set_player_animation(0, 0);
    player.sword_shot = -1;
    player.unknown_CE = (player.unknown_CF = (player.unknown_D0 = (player.boss_turn_frames = 0)));
    player.shot_wait = (player.unknown_D3 = (player.throttle_wait = (player.unknown_D5 = 0)));
    player.next_form = (player.unknown_D8[0] = (player.unknown_D8[1] = (player.unknown_D8[2] = (player.unknown_D8[3] = (player.unknown_D8[4] = (player.unknown_D8[5] = (player.unknown_D8[6] = 0)))))));
    player.unknown_D8[7] = (player.unknown_D8[8] = (player.unknown_D8[9] = (player.unknown_D8[10] = (player.unknown_D8[11] = (player.unknown_D8[12] = (player.destroyed = (player.shooting_frames = 0)))))));
    new_player_effect(10, &player.position, 0, 0);
    new_spark(5, &player.position, 0, 0);
    player.jet_flame_shot = new_player_effect(9, &player.position, 0, 0);
    player_warp.position.x = (player_warp.position.y = (player_warp.position.z = 0));
    player_warp.pitch = (player_warp.angle = (player_warp.roll = 0));
    player_warp.on = (player_warp.unknown_16 = (player_warp.unknown_14 = 0));
}

s32 player_jump(which, value, to, to2)
    s16 which;
    s16 value;
    s16 *to;
    s16 *to2;
{
    Vector unused;
    s16 n;
    s32 result;

    if (!player.in_air) {
        if (player.animation != 13) {
            set_player_animation(13, 0);
            player.frame = -0x8000;
        }
        *to = 1;
        if (value) {
            if (value * player.unknown_D8[8] < 0)
                player.unknown_D8[8] = (u32)player.unknown_D8[8] >> 2;
            n = player.unknown_D8[8] + value * 64;
            if (value > 0)
                player.unknown_D8[8] = (n > 256) ? (256) : (n);
            else
                player.unknown_D8[8] = (n < -256) ? (-256) : (n);
        } else if (player.unknown_D8[8] > 0)
            player.unknown_D8[8] = (player.unknown_D8[8] - 32 >= 0) ? ((s16)(player.unknown_D8[8] - 32)) : (0);
        else
            player.unknown_D8[8] = (player.unknown_D8[8] + 32 <= 0) ? ((s16)(player.unknown_D8[8] + 32)) : (0);
        player.camera_height -= player.unknown_D8[8];
        if (player.camera_height < 0)
            player.camera_height = 0;
        else if (player.camera_height > 0x4000)
            player.camera_height = 0x4000;
        if (player.position.y > -0x400000) {
            n = (player.position.y >> 9) + 0x2000;
            if (player.camera_height < n)
                player.camera_height = n;
        }
        player.tilt = -((0x2000 - player.camera_height) * 0x2AAA) >> 13;
        player.unknown_38.x = (player.unknown_38.z = 0);
        n = (0x1D80 - player.camera_height) / 1280;
        if (player.frame != n) {
            player.frame = n;
            *to = -1;
        }
        result = 0;
        if (which && !(*to2))
            *to2 = -which * 288;
    } else {
        if (!player.jump) {
            if (player.speed.y > 0) {
                player.camera_height -= player.unknown_D8[6];
                if (player.camera_height < 0)
                    player.camera_height = 0;
                if (player.unknown_D8[6] <= 1023)
                    player.unknown_D8[6] <<= 1;
            }
            player.tilt = -((0x2000 - player.camera_height) * 0x2AAA) >> 13;
            if (player.animation != 13) {
                set_player_animation(13, 0);
                player.frame = -0x8000;
            }
            *to = 1;
            n = (0x1D80 - player.camera_height) / 1280;
            if (player.frame != n) {
                player.frame = n;
                *to = -1;
            }
        } else if (player.speed.y < 0) {
            if (player.animation != 17)
                set_player_animation(17, 0);
        } else if (player.animation != 18) {
            set_player_animation(18, 0);
            player.unknown_BE = 58;
        }
        player.unknown_38.x = which * 0x40000;
        player.unknown_38.z = value * 0x40000;
        player.unknown_06 = 0;
        result = 2;
    }
    return result;
}

s32 player_fly(void)
{
    s16 lag;
    s32 distance2, distance3, value;
    Vector place, place2;

    place2.x = slMulFX(player.speed.x, player.speed.x);
    place2.y = slMulFX(player.speed.y, player.speed.y);
    place2.z = slMulFX(player.speed.z, player.speed.z);
    distance3 = (distance2 = slSquartFX(place2.z + (place2.x + place2.y)));
    player.speed_shown = player.throttle / 1048;
    if (player.speed_shown > 999)
        player.speed_shown = 999;
    if (!((u16)(pad_new & button_c))) {
        player.throttle = (player.throttle + 0x40000) & 0xC0000;
        if (!player.throttle)
            player.throttle = 0x100000;
        sound_play_at(15, &player.position);
        player.throttle_wait = 8;
        if (player.throttle > 0x40000 && player.jet_flame_shot >= 0)
            player_shots[player.jet_flame_shot].work[0] = 1;
    } else if (!((u16)(pad_now[0] & button_c)) && !player.throttle_wait)
        player.throttle += 0x2000;
    if (player.throttle_wait)
        player.throttle_wait--;
    if (player.throttle > 0x100000)
        player.throttle = 0x40000;
    angles_to_vector(0x4000 - player.yaw, player.pitch, player.throttle, &place);
    distance3 = player.throttle - distance3;
    if (distance3 < 0)
        distance3 = -distance3;
    place2.x = player.speed.x - place.x;
    place2.x = slMulFX(place2.x, place2.x);
    place2.y = player.speed.y - place.y;
    place2.y = slMulFX(place2.y, place2.y);
    place2.z = player.speed.z - place.z;
    place2.z = slMulFX(place2.z, place2.z);
    if (slSquartFX(place2.z + (place2.x + place2.y)) - distance3 <= 0x7FFF)
        if (player.flight_lag > 2048)
            player.flight_lag -= 1024;
        else
            player.flight_lag -= 128;
    if (player.flight_lag)
        player.flight_lag -= 32;
    if (player.flight_lag < 0)
        player.flight_lag = 0;
    if (!((u16)(pad_now[0] & button_plane_turn_left)))
        value = -0xC000;
    else
        value = 0;
    if (!((u16)(pad_now[0] & button_plane_turn_right)))
        value += 0xC000;
    angles_to_vector(-player.yaw, 0, value, &place2);
    player.speed.x = (player.speed.x >> 4) * (player.flight_lag + 0x6000 >> 7) >> 4;
    player.speed.y = (player.speed.y >> 4) * (player.flight_lag + 0x6000 >> 7) >> 4;
    player.speed.z = (player.speed.z >> 4) * (player.flight_lag + 0x6000 >> 7) >> 4;
    lag = 0x2000 - player.flight_lag;
    place.x = ((place.x >> 4) + place2.x) * (s16)(lag >> 7) >> 4;
    place.y = ((place.y >> 4) + place2.y) * (s16)(lag >> 7) >> 4;
    place.z = ((place.z >> 4) + place2.z) * (s16)(lag >> 7) >> 4;
    player.speed.x += place.x;
    player.speed.y += place.y;
    player.speed.z += place.z;
    return distance2;
}

void player_tap_timer(void)
{
    s16 value;
    s8 tap_frames2;

    value = 0;
    if (!((u16)(pad_now[0] & button_robot_right[0]))) {
        player.taps = 0;
        value = 1;
    }
    if (!((u16)(pad_now[0] & button_robot_left))) {
        player.taps = 0;
        value++;
    }
    if (!((u16)(pad_now[0] & button_down_2[0].f0))) {
        player.taps = 0;
        value++;
    }
    if (!((u16)(pad_now[0] & button_up_2))) {
        player.taps = 0;
        value++;
    }
    if (value) {
        tap_frames2 = player.tap_frames;
        player.tap_frames = tap_frames2 + 1;
        if ((u8)tap_frames2 > 31)
            player.tap_frames = 16;
    } else
        player.tap_frames = 0;
}

void player_turn(left_right, up_down)
    s16 left_right;
    s16 up_down;
{
    if (left_right) {
        if (player.unknown_D8[7] * left_right < 0)
            player.unknown_D8[7] = (u32)player.unknown_D8[7] >> 2;
        if (left_right > player.unknown_D8[7]) {
            player.unknown_D8[7] += 144;
            if (left_right < player.unknown_D8[7])
                player.unknown_D8[7] = left_right;
        } else {
            player.unknown_D8[7] -= 144;
            if (left_right > player.unknown_D8[7])
                player.unknown_D8[7] = left_right;
        }
    } else if (player.unknown_D8[7] > 0)
        player.unknown_D8[7] = (player.unknown_D8[7] - 144 < 0) ? (0) : (player.unknown_D8[7] - 144);
    else
        player.unknown_D8[7] = (player.unknown_D8[7] + 144 > 0) ? (0) : (player.unknown_D8[7] + 144);
    player.yaw -= player.unknown_D8[7];
    if (up_down) {
        if (player.camera_height < 0x2000) {
            player.camera_height += up_down << 8;
            if (player.camera_height > 0x2000)
                player.camera_height = 0x2000;
        } else {
            if (player.camera_height > 0x2000)
                player.camera_height -= up_down << 8;
            if (player.camera_height < 0x2000)
                player.camera_height = 0x2000;
        }
        player.unknown_D8[8] = 0;
        player.tilt = -((0x2000 - player.camera_height) * 0x2AAA) >> 13;
    }
}

s32 player_speed_burst(place, value2, place2)
    Vector *place;
    s32 value2;
    Vector *place2;
{
    struct { s32 f0; s32 f4; s32 f8; s16 f12; s16 f14; s16 f16; } value3;
    s16 values[2];
    s32 distance2, value;
    s16 shot;

    value3.f12 = (u32)((place->x - place2->x) * 16) >> 16;
    value3.f14 = (u32)((place->y - place2->y) * 16) >> 16;
    value3.f16 = (u32)((place->z - place2->z) * 16) >> 16;
    distance2 = slSquart(value3.f12 * value3.f12 + value3.f14 * value3.f14 + value3.f16 * value3.f16);
    value = player.unknown_6C;
    player.unknown_6C = distance2;
    if (distance2 - value > 127) {
        angles_between(place2, place, values);
        angles_to_vector(values[0], values[1], 0xA0000, &value3);
        value3.f0 += place2->x;
        value3.f4 += place2->y;
        value3.f8 += place2->z;
        shot = new_player_effect(12, &value3, 1, 0);
        if (shot >= 0) {
            player_shots[shot].angle.y = values[0];
            player_shots[shot].angle.x = values[1];
            player_shots[shot].work[0] = 24;
            player_shots[shot].work[1] = 6;
            player_shots[shot].work[2] = 24;
            player_shots[shot].work[3] = 6;
            player_shots[shot].work[4] = 24;
            player_shots[shot].work[5] = -2;
            player_shots[shot].age = 0xFFF4;
            sound_play_at(17, &value3);
        }
    }
    return distance2;
}

void player_bounce(which, place)
    s32 which;
    Vector *place;
{
    s16 values[2];
    s16 shot;

    if (player.hit & 0x8080) {
        direction_to_angles(place, values);
        if (!player.blink) {
            shot = new_player_effect(13, which, 0, 0);
            if (shot >= 0) {
                player_shots[shot].angle.y = values[0];
                player_shots[shot].angle.x = values[1];
            }
        }
    }
    if (!(player.hit & 0x8080) || (!(player.hit & 128) && !(player.form | player.transforming))) {
        place->z = 0;
        place->y = 0;
        place->x = 0;
    } else {
        place->x = -place->x;
        place->y = -place->y;
        place->z = -place->z;
    }
}

void player_shoot(void)
{
    s16 value3[4] = {0, 5, 5, 10};
    s16 player_shot, weapon2, weapon_energy2, shot;
    s32 value2, model2, kick_back2;

    if (player.charge > 47) {
        if (player.form && player.charge > 79 && !(player.charge & 7)) {
            if (player.homing_shots <= 7 && new_player_shot(6, &player.position, player.homing_shots, 0) >= 0)
                player.homing_shots++;
            if (player.homing_shots <= 7 && new_player_shot(6, &player.position, player.homing_shots, 0) >= 0)
                player.homing_shots++;
        }
        if (!((u16)(pad_new & button_b))) {
            if (player.charge) {
                player.charge_ended = 1;
                if (!player.form) {
                    new_player_shot(4, &player.position, (s16)((player.charge & 112) - 16 << 8), 0);
                    player.shot_wait = 16;
                }
            }
            if (player.homing_shots)
                player.shot_wait = 16;
            player.charge = 0;
        }
    } else {
        player.shooting_frames++;
        if (player.shooting_frames > 511)
            player.shooting_frames = 256;
        if (!((u16)(pad_now[0] & button_b))) {
            if (!player.shot_wait) {
                player_shot = -1;
                if (!player.form)
                    weapon2 = player.weapon;
                else
                    weapon2 = 0;
                value2 = weapon2;
                if (value2) {
                    weapon_energy2 = value3[player.weapon];
                    if (navigator == 6)
                        weapon_energy2 = 0;
                    player.weapon_energy -= weapon_energy2;
                    if (player.weapon_energy <= 0) {
                        player.weapon_energy = 0;
                        player.weapon_wanted = 1;
                    }
                }
                switch (value2) {
                case 0:
                    player.shooting_frames &= 15;
                    if (player.shooting_frames <= 11 && player.shooting_frames & 1) {
                        player_shot = new_player_shot(0, &player.position, 0, 0);
                        if (player.form)
                            new_player_shot(0, &player.position, 1, 0);
                    }
                    break;
                case 1:
                    if (player.shooting_frames & 1)
                        player_shot = new_player_shot(1, &player.position, 0, 0);
                    break;
                case 2:
                    if (player.shooting_frames & 1)
                        player_shot = 1;
                    break;
                case 3:
                    if (player.shooting_frames > 7 && free_player_shot_count[0] > 2) {
                        new_player_shot(3, &player.position, 0, 0);
                        new_player_shot(3, &player.position, 1, 0);
                        player_shot = new_player_shot(3, &player.position, 2, 0);
                        player.shooting_frames = 0;
                    }
                    break;
                }
                shot = player.sword_shot;
                if (shot >= 0) {
                    if (player_shot >= 0) {
                        player_shots[shot].step = 0;
                        player_shots[shot].swing_frames = 0;
                        model2 = player.model;
                        if (model2 < 0)
                            model2 = -model2;
                        if (model2 <= 10) {
                            player.held_picture = 4;
                            player.held_frames = 1;
                        }
                    }
                    player_shots[shot].more_work[6] = value2;
                    player_shots[shot].more_work[5] = 1;
                    if (!player_speed && player_shot) {
                        kick_back2 = -0x20000;
                        if (player.on_ground)
                            kick_back2 >>= 1;
                        if (player.kick_back > kick_back2)
                            player.kick_back = kick_back2;
                    }
                }
            }
            player.charge_ended = 1;
        }
        if (player.shot_wait)
            player.shot_wait--;
        if (player.unknown_D3)
            player.unknown_D3--;
    }
}

s32 player_transform(void)
{
    s32 value;

    player.pitch += player.tilt;
    player.tilt = 0;
    if (player.form) {
        player.next_form = 0x2000 - player.camera_height >> 4;
        player.unknown_D8[0] = player.pitch >> 4;
        player.unknown_D8[1] = -player.yaw_turn >> 4;
        player.unknown_D8[3] = -player.unknown_D8[2] >> 4;
        player.unknown_D8[4] = -31;
        player.unknown_D8[5] = 1;
        player.wanted_speed.y = player_fall_speed;
        player.wanted_speed.x = 0;
        player.wanted_speed.z = 0;
        value = -1;
    } else {
        player.next_form = player.position.y + 0x7000000 >> 14;
        player.next_form = player.next_form - player.camera_height >> 4;
        player.unknown_D8[0] = (player.unknown_D8[1] = (player.unknown_D8[2] = (player.unknown_D8[3] = 0)));
        player.unknown_D8[4] = -17;
        player.unknown_D8[5] = -1;
        player.wanted_speed.y = player_fall_speed >> 1;
        player.wanted_speed.x = player.speed.x;
        player.wanted_speed.z = player.speed.z;
        value = 1;
        new_player_effect(14, &player.position, 3, 0);
    }
    player.unknown_38.x = (player.unknown_38.y = (player.unknown_38.z = 0));
    player.camera_height += player.next_form;
    player.pitch -= player.unknown_D8[0];
    player.yaw_turn += player.unknown_D8[1];
    player.transforming = 16;
    player.speed_shown = 0;
    player.state = 0;
    set_player_animation(15, value);
    player.shot_wait = (player.unknown_D3 = (player.throttle_wait = (player.unknown_D5 = 0)));
    sound_play_at(14, &player.position);
    return 0;
}

void player_revive(void)
{
    player.state = 0;
    player.form = (player.next_form + 1) & 1;
    player.transforming = 256;
    player.destroyed = 0;
    camera_asked = 0;
    player.energy_change = 0x1000;
    player.unknown_9C = (player.next_form = 0);
    new_player_effect(10, &player.position, 0, 0);
}

s32 player_die_task(void)
{
    s32 shown;
    Vector place;

    shown = 7;
    if (!player.sword_frames) {
        player.sword_frames++;
        if (stage_result <= 0) {
            camera_asked = shown;
            stage_end_asked = -2;
        }
        cameras[shown].position.x = cameras[0].position.x;
        cameras[shown].position.y = cameras[0].position.y;
        cameras[shown].position.z = cameras[0].position.z;
        cameras[shown].pitch = cameras[0].pitch;
        cameras[shown].yaw = cameras[0].yaw;
        cameras[shown].roll = cameras[0].roll;
        cameras[shown].distance = cameras[0].distance;
        cameras[shown].height = cameras[0].height;
        player.unknown_D8[1] = -64;
        if (cameras[shown].roll < -0x1800)
            player.unknown_D8[1] = 32;
        if (cameras[shown].roll > 0)
            cameras[shown].roll = 0;
        player.unknown_D8[0] = 512;
    }
    if (!(player.unknown_9C & 1)) {
        place.x = (random() - 0x8000) * 64 + player.position.x;
        place.y = (random() - 0x8000) * 64 + player.position.y;
        place.z = (random() - 0x8000) * 64 + player.position.z;
        new_player_shot(11, &place, (u16)((random() & 0x2000) | (player.unknown_9C & 3)), 0);
    }
    if (cameras[shown].height > 0) {
        cameras[shown].height -= 0x20000;
        if (cameras[shown].height < 0)
            cameras[shown].height = 0;
    } else {
        cameras[shown].height += 0x20000;
        if (cameras[shown].height > 0)
            cameras[shown].height = 0;
    }
    cameras[shown].distance += 0x80000;
    if (cameras[shown].roll < -0x3800 && player.unknown_D8[1] < 0)
        player.unknown_D8[1] = 0;
    if (cameras[shown].roll > 0x3800 && player.unknown_D8[1] > 0)
        player.unknown_D8[1] = 0;
    cameras[shown].roll += player.unknown_D8[1];
    cameras[shown].yaw += player.unknown_D8[0];
    if (player.unknown_D8[0] > 64)
        player.unknown_D8[0] -= 3;
    return 0;
}

s32 player_sword_task(void)
{
    if (++player.sword_frames > 9) {
        player.state = 0;
        if (player.sword_shot >= 0)
            player_shots[player.sword_shot].swing_frames = 0xFFFF;
    }
    return 0;
}

s32 player_sword_task_2(void)
{
    if (++player.sword_frames > 11) {
        player.state = 0;
        if (player.sword_shot >= 0)
            player_shots[player.sword_shot].swing_frames = 0xFFFF;
    }
    return 0;
}

s32 player_walk(which, value)
    s16 which;
    s16 value;
{
    s16 sword, turn, step, side, picture;
    s32 result, x, z;

    sword = (result = 0);
    player.state = 0;
    if (!((u16)(pad_new & button_b)))
        player.unknown_06 = !(~pad_before & 0xF000) || !(~pad_now[0] & 0xF000);
    else if ((u16)(pad_now[0] & button_b))
        player.unknown_06 = 0;
    if (player.in_air)
        player.unknown_06 = 1;
    turn = 0;
    if (!((u16)(pad_now[0] & button_robot_turn_left))) {
        if ((u16)(button_robot_turn_right & pad_now[0]))
            turn = 576;
    } else if (!((u16)(pad_now[0] & button_robot_turn_right)))
        turn = -576;
    if ((s16)player.unknown_D8[7] * turn > 0) {
        if (player.next_form < 128)
            player.next_form++;
        if (player.next_form > 12)
            turn = turn + (turn >> 1);
    } else
        player.next_form = 1;
    picture = 0;
    if (player.unknown_06)
        result = (s16)player_jump(which, value, &sword, &turn, (u16)(player.in_air + 1) & 1);
    else {
        player.jump = 0;
        result = 2;
        player_tap_timer();
        step = 0;
        if (!player.tap_frames) {
            if (turn) {
                step = 1;
                if (player.unknown_D8[7] < 0)
                    step = 2;
            } else if (player.animation)
                if (!player.unknown_BE)
                    player.unknown_AA = (player.frame < ((u16 (*)[4])player_animations)[player.animation][0] >> 1) ? (-1) : (1);
                else
                    player.unknown_B2 = -2;
            x = (z = 0);
        } else {
            z = value * 0x80000;
            x = which * 0x80000;
            side = -1;
            if (z > 0) {
                step = 7;
                x >>= 1;
                side = 0;
                picture = 0;
            } else if (x) {
                side = 1;
                step = 5;
                if (x > 0) {
                    step = 6;
                    side = 2;
                }
                z >>= 1;
                picture = (x > 0) ? (39) : (26);
            } else if (z < 0) {
                step = 4;
                z = z * 3 >> 2;
                picture = 40;
            }
            if (player.tap_frames == 6 && side >= 0)
                new_player_effect(14, &player.position, (u16)side, 0);
        }
        if (step && step != player.animation) {
            set_player_animation((u16)step, 0);
            if (picture) {
                player.held_picture = (player.unknown_BE = picture);
                player.held_frames = 2;
            }
        } else if (step && stage == 3)
            if (!player.on_ground && player.frame == 3)
                player.unknown_B2 = 2;
        player.unknown_38.x = x;
        player.unknown_38.z = z;
    }
    player_turn(turn, result);
    if (player.on_ground && !((u16)(pad_new & button_c))) {
        player.jump = 1;
        player.on_ground = 0;
        player.wanted_speed.x >>= 1;
        player.wanted_speed.z >>= 1;
        player.speed.y = (player_speed) ? (-0x110000) : (-0xC0000);
        new_player_effect(14, &player.position, 3, 0);
        sound_play_at(15, &player.position);
    }
    if (player.in_air && !player.jump)
        return sword;
    step = 0;
    side = player.sword_shot;
    if (side >= 0 && player.charge < 48 && player_shots[side].work[0] && !((u16)(pad_new & button_b))) {
        player.state = 1;
        set_player_animation(11, 1);
        step = 1;
        player.unknown_CE = 0;
        player.unknown_CF = 0;
        sound_play_at(16, &player.position);
    }
    if (step) {
        player.sword_frames = 0;
        player.unknown_38.x = (player.unknown_38.z = 0);
        step = player.sword_shot;
        if (step >= 0) {
            player_shots[step].step = player.state;
            player_shots[step].swing_frames = 0;
            player_shots[step].work[1] = 0;
        }
    }
    return sword;
}

void player_face_boss(void)
{
    s16 angles[2];
    Vector unused;
    s32 flying, angle;
    s16 n;

    if (!stage_result) {
        if (!player.boss_turn_frames && !player.transforming && (*((s16 *)(&pad_new)) & 112) != 112 && (n = target) >= 0 && second_battle)
            player.boss_turn_frames = 24;
        if (player.boss_turn_frames) {
            player.boss_turn_frames--;
            n = target;
            if (n >= 0) {
                angles_between(&player.position, &targets[n].x, angles);
                angles[0] = 0x4000 - angles[0];
                player.yaw += (s16)(angles[0] - player.yaw) >> 3;
                if (player.form) {
                    angle = (s16)(angles[1] - player.pitch) >> 3;
                    player.pitch = player.pitch + angle;
                }
            } else
                player.boss_turn_frames = 0;
        } else {
            flying = 0;
            if (player.form || player.transforming)
                flying = 1;
            if (flying && player.position.y >= -0x240000 && player.pitch + player.tilt < 0)
                player.pitch += -player.pitch >> 3;
        }
    }
}

void player_accelerate(void)
{
    Vector d;
    s32 left, y, up, most;
    s16 angle;

    d.x = player.wanted_speed.x - player.speed.x;
    d.z = player.wanted_speed.z - player.speed.z;
    y = player.acceleration;
    if ((player.wanted_speed.x > 0 && player.speed.x < 0) || (player.wanted_speed.x < 0 && player.speed.x > 0) || (player.wanted_speed.z > 0 && player.speed.z < 0) || (0 > player.wanted_speed.z && 0 < player.speed.z))
        y *= 2;
    if (d.x && d.z) {
        angle = slAtan(d.x, d.z);
        player.speed.x += slMulFX(slCos(angle), y);
        player.speed.z += slMulFX(slSin(angle), y);
    } else {
        if (d.x)
            player.speed.x += (d.x <= 0) ? (-y) : (y);
        if (d.z)
            player.speed.z += (d.z <= 0) ? (-y) : (y);
    }
    if (d.x >= 0) {
        left = player.wanted_speed.x - player.speed.x;
        if (left < 0)
            player.speed.x = player.wanted_speed.x;
    } else {
        left = (u32)(player.wanted_speed.x - player.speed.x);
        if (left > 0)
            player.speed.x = player.wanted_speed.x;
    }
    if (d.z >= 0) {
        left = player.wanted_speed.z - player.speed.z;
        if (left < 0)
            player.speed.z = player.wanted_speed.z;
    } else {
        left = player.wanted_speed.z - player.speed.z;
        if (left > 0)
            player.speed.z = player.wanted_speed.z;
    }
    up = player.speed.y;
    most = player.wanted_speed.y;
    if (up < most)
        player.speed.y = ((up += player.acceleration) > most) ? (most) : (up);
    else if (up > most)
        player.speed.y = ((up -= player.acceleration) < most) ? (most) : (up);
}

void rotate_by_yaw(place, place2)
    Vector *place;
    Vector *place2;
{
    s32 sine, cosine, product, product2;

    sine = slSin((s16)(-player.yaw));
    cosine = slCos((s16)(-player.yaw));
    product = slMulFX(cosine, place->x);
    place2->x = product - slMulFX(sine, place->z);
    place2->y = 0;
    product2 = slMulFX(sine, place->x);
    place2->z = product2 + slMulFX(cosine, place->z);
}

void set_player_animation(number, how)
    u16 number;
    s32 how;
{
    player.animation = number;
    player.unknown_B2 = -1;
    player.unknown_B4 = player_animation_models[number].sound >> 1;
    player.frames = player_animation_models[number].frames;
    player.unknown_AA = how;
    if ((s16)how >= 0)
        player.frame = 0;
    else
        player.frame = player.frames - 1;
    player.held_picture = (player.held_frames = (player.unknown_BE = 0));
}

s32 player_animation_step(void)
{
    s32 r, frame;

    r = 0;
    if (player.unknown_B2 < 0)
        if (player.unknown_B2 < -1)
            r = 0xFFFF;
        else {
            r = 1;
            player.unknown_B2 = player.unknown_B4;
        }
    else if (--player.unknown_B2 <= 0) {
        r = 1;
        player.unknown_B2 = player.unknown_B4;
        if (player.unknown_AA >= 0) {
            if (player.frame >= 0)
                player.frame++;
            else
                player.frame--;
            if ((frame = player.frame) < 0)
                frame = -frame;
            if (frame >= player.frames)
                if (player.unknown_AA > 0)
                    r = 0xFFFF;
                else
                    player.frame = 0;
        } else if (player.frame)
            if (player.frame > 0)
                player.frame--;
            else
                player.frame++;
        else {
            player.frame = 0;
            r = 0xFFFF;
        }
    }
    return r;
}

void load_player_picture(void)
{
    s32 zero = 0;
    u16 *shown;
    u16 *to;
    u16 *from;
    s32 at;
    u16 kind, n, count, word, m;

    if (player.model != player.unknown_BC) {
        player.unknown_BC = player.model;
        kind = (player.model >= 0) ? (player.model) : (-player.model);
        shown = player_picture_colors;
        player.unknown_A6 = (player.unknown_A6 + 1) & 1;
        if (player.unknown_A6)
            at = 0xF600;
        else
            at = 0xEE00;
        if (player.unknown_A6)
            shown += 4;
        shown[2] = at;
        *shown = player_pictures[kind].size;
        shown[1] = (u16)player_pictures[kind].address;
        shown[1] *= 2;
        shown[3] = (*((s16 *)shown) << 5) | shown[1];
        to = (u8 *)VDP1_VRAM + at * 8;
        from = player_pictures[kind].picture | 0x20000000;
        count = player_pictures[kind].count;
        do {
            word = *(from++);
            for (m = word >> 8; m; m--) {
                *to = zero;
                to++;
            }
            n = word & 255;
            while (n) {
                *(to++) = *(from++);
                n--;
            }
            count--;
        } while (count);
    }
}

void draw_player(void)
{
    s16 shakes[4][2] = {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
    SpritePlace sprite;
    Vector place;
    s16 bank;
    s32 height;
    u8 index;

    if (!player.hidden) {
        bank = player.unknown_A6 != 0;
        player_look[bank].unknown_8 = (player_look_2[bank].unknown_8 = (player.model >= 0) ? (2) : (18));
        slPushMatrix();
        slLoadMatrix(view_matrix);
        if (!player.form) {
            height = 0x40000;
            height -= player.transforming * 2048;
        } else {
            height = -0x40000;
            height += player.transforming * 2048;
        }
        sprite.x = player.position.x;
        sprite.y = player.position.y - height;
        sprite.z = player.position.z;
        if (!(*((s16 *)(&camera)) & 3)) {
            sprite.z = slConvert3Dto2D(&sprite, &sprite);
            sprite.x = (place.x = sprite.x << 16);
            sprite.y = (place.y = sprite.y << 16);
            sprite.scale = 0x10000;
            if (player.blink) {
                sprite.x = (shakes[player.blink & 3][0] << 16) + place.x;
                sprite.y = (shakes[player.blink & 3][1] << 16) + place.y;
            }
            sprite.z += 0x200000;
            slDispSprite(&sprite, &player_look[bank], (s16)(player.yaw_turn * 384));
            if (player.hit_flash >= 0) {
                sprite.x = place.x;
                sprite.y = place.y;
                sprite.z = 0x460000;
                slDispSprite(&sprite, &player_look_2[bank], (s16)(player.yaw_turn * 384));
            }
        } else if (1 == (*((s16 *)(&camera)) & 3)) {
            sprite.scale = 0x8280;
            slPutSprite(&sprite, &player_look[bank], (s16)(player.yaw_turn * 384));
        } else {
            sprite.y -= 0x80000;
            sprite.scale = slCheckOnScreen(&sprite, 0x400000);
            if (sprite.scale > 0 && sprite.scale < 0x6000000) {
                slTranslate(sprite.x, sprite.y, sprite.z);
                slRotY((s16)(player.yaw - 0x4000));
                slRotZ((s16)(-player.pitch));
                slScale(0x1000, 0x1000, 0x1000);
                bank = player.form != 0;
                index = bank + 33;
                draw_model_tree(((s32 *)0x250000)[index]);
            }
        }
        slPopMatrix();
    }
    player.hit_flash = 0;
}

void player_panel_task(void)
{
    u8 values[32];
    struct { s16 f0; s16 f2; s16 f4; u8 pad0[2]; s16 f8; u8 pad1[2]; s32 f12; } values2;
    s32 x, z2, z3, charge2, most;

    memcpy(values, player_panel_texts, 32);
    x = player_warp.position.x;
    if (x | (most = player_warp.position.y) | (z3 = player_warp.position.z)) {
        z2 = 0;
        player.position.x = x;
        player.position.y = most;
        player.position.z = z3;
        player.speed.z = z2;
        player.speed.y = z2;
        player.speed.x = z2;
        player_warp.position.z = z2;
        player_warp.position.y = z2;
        player_warp.position.x = z2;
        player.pitch = player_warp.pitch;
        player.yaw = player_warp.angle;
        player.tilt = player_warp.roll;
        player_warp.pitch = (player_warp.angle = (player_warp.roll = 0));
    }
    if (camera <= 1) {
        slPrint((u8 *)values + player.weapon * 2 * 4, text_locate(2, 16));
        values2.f0 = 1;
        values2.f2 = 17;
        values2.f4 = 7;
        values2.f8 = 1;
        values2.f12 = slDivFX(0x7800000, player.weapon_energy * 0x10000);
        if (player.weapon)
            draw_gauge(*((Block16 *)(&values2)));
        else
            clear_gauge(*((Block16 *)(&values2)));
    }
    charge2 = (s16)player.charge;
    if (!player.form) {
        most = 96;
        z2 = 48;
    } else {
        most = 96;
        z2 = 80;
    }
    if (charge2 > most)
        charge2 = most;
    if (camera <= 1) {
        values2.f2 = 18;
        values2.f8 = 2;
        if (charge2 > z2) {
            values2.f8 = frame_count;
            values2.f8 &= 1;
        }
        values2.f12 = slDivFX(most << 16, charge2 << 16);
        draw_gauge(*((Block16 *)(&values2)));
    }
    if (item_weapon) {
        player.weapon_wanted = item_weapon;
        item_weapon = 0;
    }
    player.energy_change += player_warp.unknown_14;
    player_warp.unknown_14 = 0;
    if (player_warp.on) {
        player.form = player_warp.on & 1;
        player.transforming = 256;
        player_warp.on = 0;
    }
}

s32 get_chain_points(s32 count)
{
    s32 values[8];

    values[0] = 0;
    values[1] = 0;
    values[2] = 10;
    values[3] = 50;
    values[4] = 100;
    values[5] = 150;
    values[6] = 200;
    values[7] = 300;
    if (count <= 7)
        return values[count];
    return (count - 7) * 500;
}
