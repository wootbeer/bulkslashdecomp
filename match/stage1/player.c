/* Player */
#include "stage.h"

typedef struct { s8 * f0; u8 pad0[4]; } Of_data_0605963C;
extern Player player;
extern PlayerShot player_shots[48];
extern u16 data_06069E4E;
extern Of_data_0605963C data_0605963C[];
extern s32 slAtan(), slSquart(), angles_between(), angles_to_vector(), new_player_effect(), sound_play_at(), slCos(), slMulFX(), slSin();

void direction_to_angles(Vector *x_y_z, s16 *two_angles)
{
    s32 y2;

    *two_angles = slAtan(x_y_z->x, x_y_z->z);
    y2 = x_y_z->y;
    two_angles[1] = -slAtan(slSquart((s16)((u32)x_y_z->x >> 16) * (s16)((u32)x_y_z->x >> 16) + (s16)((u32)x_y_z->z >> 16) * (s16)((u32)x_y_z->z >> 16)) * 0x10000, y2);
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
