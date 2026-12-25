/* by itself: its declarations differ from the others' */
#include "stage.h"
extern Player player;
typedef struct { u16 f0; u8 pad0[6]; } Of_player_animations;
extern Of_player_animations player_animations[];
extern PlayerShot player_shots[48];
extern s16 button_b;
extern s16 button_c;
extern s16 data_06023634;
extern s16 data_0602363A;
extern s32 data_0605C978;
extern u16 pad_before;
extern u16 pad_new;
extern u16 pad_now[];
extern s16 stage;
extern s32 new_player_effect();
extern s32 player_jump();
extern void player_tap_timer();
extern void player_turn();
extern void set_player_animation();
extern s32 sound_play_at();
s32 player_walk(s16 a0, s16 a1){
    s16 sword, turn;
    s32 result, x, z;
    s16 step, side;
    s16 picture;

    sword = result = 0;
    player.state = 0;
    if (!(u16)(pad_new & button_b))
        player.unknown_06 = !(~pad_before & 0xF000) || !(~pad_now[0] & 0xF000);
    else if ((u16)(pad_now[0] & button_b))
        player.unknown_06 = 0;
    if (player.in_air)
        player.unknown_06 = 1;
    turn = 0;
    if (!(u16)(pad_now[0] & data_0602363A)) {
        if ((u16)(data_06023634 & pad_now[0]))
            turn = 576;
    } else if (!(u16)(pad_now[0] & data_06023634))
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
        result = (s16)player_jump(a0, a1, &sword, &turn, (u16)(player.in_air + 1) & 1);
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
            } else if (player.animation) {
                if (!player.unknown_BE)
                    player.unknown_AA = player.frame < ((u16 (*)[4])player_animations)[player.animation][0] >> 1 ? -1 : 1;
                else
                    player.unknown_B2 = -2;
            }
            x = z = 0;
        } else {
            z = a1 * 0x80000;
            x = a0 * 0x80000;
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
                picture = x > 0 ? 39 : 26;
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
                player.held_picture = player.unknown_BE = picture;
                player.held_frames = 2;
            }
        } else if (step && stage == 3) {
            if (!player.on_ground && player.frame == 3)
                player.unknown_B2 = 2;
        }
        player.unknown_38.x = x;
        player.unknown_38.z = z;
    }
    player_turn(turn, result);
    if (player.on_ground && !(u16)(pad_new & button_c)) {
        player.jump = 1;
        player.on_ground = 0;
        player.wanted_speed.x >>= 1;
        player.wanted_speed.z >>= 1;
        player.speed.y = data_0605C978 ? -0x110000 : -0xC0000;
        new_player_effect(14, &player.position, 3, 0);
        sound_play_at(15, &player.position);
    }
    if (player.in_air && !player.jump)
        return sword;
    step = 0;
    side = player.sword_shot;
    if (side >= 0 && player.charge < 48 && player_shots[side].work[0] && !(u16)(pad_new & button_b)) {
        player.state = 1;
        set_player_animation(11, 1);
        step = 1;
        player.unknown_CE = 0;
        player.unknown_CF = 0;
        sound_play_at(16, &player.position);
    }
    if (step) {
        player.sword_frames = 0;
        player.unknown_38.x = player.unknown_38.z = 0;
        step = player.sword_shot;
        if (step >= 0) {
            player_shots[step].step = player.state;
            player_shots[step].swing_frames = 0;
            player_shots[step].work[1] = 0;
        }
    }
    return sword;
}

