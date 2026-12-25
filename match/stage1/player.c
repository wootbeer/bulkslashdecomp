/* Player */
#include "stage.h"

typedef struct { s16 f0; u8 pad0[14]; } Of_button_down_2;
typedef struct { s8 * f0; u8 pad0[4]; } Of_data_0605963C;
extern Of_button_down_2 button_down_2[];
extern Player player;
extern s16 button_up_2, data_06023430, data_060235E8[], button_b, navigator;
extern u16 pad_now[], pad_new, data_06069E4E;
extern PlayerShot player_shots[48];
extern s32 data_0605C978, data_0605EF48;
extern u8 free_player_shot_count[];
extern Of_data_0605963C data_0605963C[];
extern s32 slAtan(), slSquart(), angles_between(), angles_to_vector(), new_player_effect(), sound_play_at(), new_player_shot(), slCos();
extern s32 slMulFX(), slSin();
extern void set_player_animation();

void direction_to_angles(Vector *x_y_z, s16 *two_angles)
{
    s32 y2;

    *two_angles = slAtan(x_y_z->x, x_y_z->z);
    y2 = x_y_z->y;
    two_angles[1] = -slAtan(slSquart((s16)((u32)x_y_z->x >> 16) * (s16)((u32)x_y_z->x >> 16) + (s16)((u32)x_y_z->z >> 16) * (s16)((u32)x_y_z->z >> 16)) * 0x10000, y2);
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

void player_picture_step(void)
{
    player.model = data_0605963C[player.animation].f0[player.frame];
    if (player.held_frames) {
        player.model = player.held_picture;
        player.held_frames--;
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
