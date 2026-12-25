/* Player */
#include "stage.h"

typedef struct { s32 f0; s32 f4; s32 f8; s16 f12; s16 f14; s16 f16; u16 f18; s16 f20; s16 f22; } Of_player_warp;
typedef struct { s16 f0; u8 pad0[14]; } Of_button_down_2;
typedef struct { s8 * f0; u8 pad0[4]; } Of_data_0605963C;
typedef struct { u16 picture, unknown_2, color, unknown_6, unknown_8; } SpriteLook;
typedef struct { FIXED x, y, z, scale; } SpritePlace;
typedef struct { s32 x[4]; } Block16;
extern Player player;
extern Of_player_warp player_warp;
extern u8 data_060283EC[], free_player_shot_count[], view_matrix[], data_0602B504[];
extern s32 data_0605C978, data_0605EF48;
extern s16 stage, button_c, data_06023526, data_0602356C, button_up_2, data_06023430, data_060235E8[], button_b, navigator, camera, frame_count;
extern s16 item_weapon;
extern PlayerShot player_shots[48];
extern u16 pad_new, pad_now[], data_06069E4E;
extern Of_button_down_2 button_down_2[];
extern Of_data_0605963C data_0605963C[];
extern SpriteLook data_06059148[], data_0605915C[];
extern s32 slAtan(), slSquart(), new_player_effect(), new_spark(), angles_to_vector(), slMulFX(), slSquartFX(), sound_play_at(), angles_between();
extern s32 new_player_shot(), slCos(), slSin(), draw_model_tree(), slCheckOnScreen(), slConvert3Dto2D(), slDispSprite(), slPopMatrix();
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

    memcpy(values, data_060283EC, 56);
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
    player.wanted_speed.y = data_0605EF48;
    player.acceleration = data_0605C978;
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
    player_warp.f0 = (player_warp.f4 = (player_warp.f8 = 0));
    player_warp.f12 = (player_warp.f14 = (player_warp.f16 = 0));
    player_warp.f18 = (player_warp.f22 = (player_warp.f20 = 0));
}

s32 player_jump(s16 which, s16 value, s16 *to, s16 *to2)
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
    if (!((u16)(pad_now[0] & data_0602356C)))
        value = -0xC000;
    else
        value = 0;
    if (!((u16)(pad_now[0] & data_06023526)))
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
    if (!((u16)(pad_now[0] & data_060235E8[0]))) {
        player.taps = 0;
        value = 1;
    }
    if (!((u16)(pad_now[0] & data_06023430))) {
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

s32 player_speed_burst(Vector *place, s32 value2, Vector *place2)
{
    struct 
{ s32 f0; s32 f4; s32 f8; s16 f12; s16 f14; s16 f16; } value3;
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

void player_bounce(s32 which, Vector *place)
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
                    if (!data_0605C978 && player_shot) {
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
        player.wanted_speed.y = data_0605EF48;
        player.wanted_speed.x = 0;
        player.wanted_speed.z = 0;
        value = -1;
    } else {
        player.next_form = player.position.y + 0x7000000 >> 14;
        player.next_form = player.next_form - player.camera_height >> 4;
        player.unknown_D8[0] = (player.unknown_D8[1] = (player.unknown_D8[2] = (player.unknown_D8[3] = 0)));
        player.unknown_D8[4] = -17;
        player.unknown_D8[5] = -1;
        player.wanted_speed.y = data_0605EF48 >> 1;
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
    data_06069E4E = 0;
    player.energy_change = 0x1000;
    player.unknown_9C = (player.next_form = 0);
    new_player_effect(10, &player.position, 0, 0);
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

void rotate_by_yaw(Vector *place, Vector *place2)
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

void player_picture_step(void)
{
    player.model = data_0605963C[player.animation].f0[player.frame];
    if (player.held_frames) {
        player.model = player.held_picture;
        player.held_frames--;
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
        data_06059148[bank].unknown_8 = (data_0605915C[bank].unknown_8 = (player.model >= 0) ? (2) : (18));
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
        if (!(camera & 3)) {
            sprite.z = slConvert3Dto2D(&sprite, &sprite);
            sprite.x = (place.x = sprite.x << 16);
            sprite.y = (place.y = sprite.y << 16);
            sprite.scale = 0x10000;
            if (player.blink) {
                sprite.x = (shakes[player.blink & 3][0] << 16) + place.x;
                sprite.y = (shakes[player.blink & 3][1] << 16) + place.y;
            }
            sprite.z += 0x200000;
            slDispSprite(&sprite, &data_06059148[bank], (s16)(player.yaw_turn * 384));
            if (player.hit_flash >= 0) {
                sprite.x = place.x;
                sprite.y = place.y;
                sprite.z = 0x460000;
                slDispSprite(&sprite, &data_0605915C[bank], (s16)(player.yaw_turn * 384));
            }
        } else if (1 == (camera & 3)) {
            sprite.scale = 0x8280;
            slPutSprite(&sprite, &data_06059148[bank], (s16)(player.yaw_turn * 384));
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
    struct 
{ s16 f0; s16 f2; s16 f4; u8 pad0[2]; s16 f8; u8 pad1[2]; s32 f12; } values2;
    s32 x, z2, z3, charge2, most;

    memcpy(values, data_0602B504, 32);
    x = player_warp.f0;
    if (x | (most = player_warp.f4) | (z3 = player_warp.f8)) {
        z2 = 0;
        player.position.x = x;
        player.position.y = most;
        player.position.z = z3;
        player.speed.z = z2;
        player.speed.y = z2;
        player.speed.x = z2;
        player_warp.f8 = z2;
        player_warp.f4 = z2;
        player_warp.f0 = z2;
        player.pitch = player_warp.f12;
        player.yaw = player_warp.f14;
        player.tilt = player_warp.f16;
        player_warp.f12 = (player_warp.f14 = (player_warp.f16 = 0));
    }
    if (*((u16 *)(&camera)) <= 1) {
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
    if (*((u16 *)(&camera)) <= 1) {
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
    player.energy_change += player_warp.f20;
    player_warp.f20 = 0;
    if (player_warp.f18) {
        player.form = player_warp.f18 & 1;
        player.transforming = 256;
        player_warp.f18 = 0;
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
        return *((s32 *)((u8 *)values + count * 4));
    return (count - 7) * 500;
}
