/* Talk more */
#include "stage.h"

extern s16 stage, navigator_mood, navigator_who, line, line_argument, target, targets_left, target_direction, player_energy, chatter_left;
extern s16 navigator, second_battle, navigator_level;
extern Navigator navigator_on;
extern Player player;
extern u8 faces_start[], stage_start_clips[], faces_moving[], faces_target[], faces_direction[], faces_hurt[][3], faces_kills[][6], faces_time[];
extern u8 faces_item[], faces_energy[], faces_boss[][4], faces_boss_hurt[], faces_boss_end[], faces_lost[], faces_won[][6], chatter_order[];
extern u8 face_colors[];
extern s8 lines_with_faces[], faces_chatter[][2];
extern StageLog stage_log;
extern s32 warning_times[], time_left;
extern void dim_face(), end_line(), start_face(), start_line(), open_voice(), say_line(), slDMACopy(), load_faces(), stop_navigator();
extern s32 slRandom(), voice_play(), voice_status(), start_color_fade();
extern s16 line_talking();

void line_task(void)
{
    s16 mood, status, wait, n, i, size, energy;
    s32 level;
    u16 first;

    mood = navigator_mood >> 13;
    level = mood;
    if (level > 2)
        level = 2;
    status = voice_status();
    wait = navigator_on.moves;
    if (!wait)
        navigator_on.moves++;
    switch (line) {
    case 1:
        if (!wait) {
            if (navigator_on.who == 6 && !level) {
                start_face(11);
                navigator_on.pose_delay = 16;
            } else {
                start_face(0);
                voice_play(level, 0);
            }
            target = -1;
        }
        break;
    case 2:
        if (!wait) {
            start_face(faces_start[navigator_who]);
            voice_play(stage_start_clips[stage] + 3, 0);
        }
        if (!line_talking())
            start_line(14, 0);
        break;
    case 3:
        if (!wait)
            if (!navigator_on.line_choice) {
                start_face(faces_moving[navigator_on.who]);
                voice_play(6, 0);
            } else {
                start_face(faces_target[navigator_who]);
                voice_play(7, 0);
            }
        else if (!navigator_on.line_choice && navigator_on.who == 5 && navigator_on.moves == 1 && !navigator_on.posing) {
            start_face(3);
            navigator_on.moves++;
        }
        break;
    case 4:
        switch (wait) {
        case 0:
            start_face(faces_chatter[navigator_who][0]);
            voice_play(8, 0);
            break;
        case 1:
            if (!navigator_on.posing) {
                navigator_on.moves++;
                n = faces_chatter[navigator_on.who][1];
                if (n >= 0) {
                    start_face(n);
                    voice_play(9, 0);
                }
            }
            break;
        case 2:
            if (!navigator_on.posing)
                end_line();
            break;
        }
        break;
    case 5:
        if (!wait) {
            navigator_on.line_priority = 99;
            first = faces_direction[navigator_on.who];
            start_face((navigator_on.line_choice & 255) + first);
            voice_play((navigator_on.line_choice & 255) + 10, 0);
            navigator_on.blinks = 3;
            navigator_on.frames = 0;
        }
        if (navigator_on.frames & 1 && navigator_on.blinks && slRandom() < 0x6000) {
            navigator_on.blinks--;
            dim_face(1);
            navigator_on.lit = 2;
        }
        if (!line_talking())
            start_line(12, line_argument);
        break;
    case 6:
        if (!wait) {
            n = 0;
            if (line_argument > 7)
                n = 1;
            if (line_argument > 15)
                n++;
            start_face(faces_hurt[navigator_who][n]);
            voice_play(n + 13, 0);
        }
        break;
    case 7:
        if (!wait) {
            navigator_on.line_priority--;
            start_face(faces_kills[navigator_on.who][navigator_on.line_choice]);
            voice_play(navigator_on.line_choice + 16, 0);
        }
        break;
    case 8:
        if (!wait)
            if (!navigator_on.line_choice) {
                start_face(faces_time[navigator_on.who]);
                voice_play(74, 0);
            } else {
                switch (navigator_who) {
                default:
                    start_face(10);
                    break;
                case 3:
                    start_face(9);
                    break;
                case 1:
                    start_face(11);
                    break;
                }
                voice_play(22, 0);
            }
        else if (navigator_on.who == 3 && navigator_on.frames == 270)
            start_face(10);
        break;
    case 9:
        if (!wait)
            if (navigator_on.line_choice) {
                start_face(1);
                navigator_on.pose_delay = 2;
                voice_play(23, 0);
            } else
                navigator_on.posing = 0;
        if (!line_talking()) {
            n = 11;
            if (level > 1)
                n = 15;
            start_line(n, 0);
            navigator_on.dim = 0;
        }
        break;
    case 10:
        if (!wait) {
            start_face(faces_item[navigator_on.who]);
            voice_play(navigator_on.line_choice + 24, 0);
        }
        break;
    case 11:
        if (!wait) {
            navigator_on.dim = 1;
            start_face(faces_energy[navigator_on.who]);
            n = -player.yaw - (s16)(target_direction - 0x4000);
            voice_play(((u16)(n + 0x2000) >> 14) + 28, 0);
        }
        break;
    case 12:
        if (!wait && level > 0) {
            start_face(3);
            n = (u8)(line_argument >> 8);
            voice_play(n + 32, 0);
        }
        if (!line_talking()) {
            if (navigator_on.asked == 6)
                navigator_on.asked = (navigator_on.asked_choice = (navigator_on.asked_priority = 0));
            energy = player_energy;
            n = 0;
            if (energy < 0x800 && energy < slRandom() >> 4)
                n = 1;
            if (n)
                start_line(13, 0);
            else
                end_line();
        }
        break;
    case 13:
        if (!wait) {
            if (navigator_on.last_line == 5 || navigator_on.last_line == 12) {
                n = (slRandom() & 0xFFFF) * 3 >> 16;
                if (player_energy < 256)
                    n = 3;
            } else
                n = line_argument;
            start_face(faces_boss[navigator_who][n]);
            voice_play(n + 39, 0);
        }
        if (navigator_on.asked == 6)
            navigator_on.asked = (navigator_on.asked_choice = (navigator_on.asked_priority = 0));
        break;
    case 14:
        switch (wait) {
        case 0:
            if (targets_left) {
                start_face(faces_boss_hurt[navigator_on.who]);
                navigator_on.pose_delay = 2;
                voice_play(43, 0);
            } else
                end_line();
            break;
        case 1:
            if (!status) {
                navigator_on.moves++;
                n = targets_left - 1;
                if (n >= 0)
                    voice_play(n + 44, 0);
            }
            break;
        case 2:
            if (!line_talking())
                end_line();
            break;
        }
        break;
    case 15:
        if (!wait) {
            navigator_on.dim = 1;
            start_face(2);
            i = faces_boss_end[navigator_on.who];
            size = (u32)0x10000 / (u16)i;
            n = -player.yaw - (s16)(target_direction - 0x4000);
            n += size >> 1;
            n = (u16)n / size;
            if (n >= i)
                n = i - 1;
            voice_play(n + 55, 0);
        }
        break;
    case 16:
        if (!wait) {
            start_face(faces_lost[navigator_who]);
            voice_play(67, 0);
        }
        break;
    case 17:
        if (!wait) {
            n = 2;
            if (mood == 1)
                n = 3;
            if (mood == 2)
                n = 5;
            if (chatter_left <= 0) {
                for (i = 0; i < 8; i++)
                    chatter_order[i] = i;
                chatter_left = n;
            }
            i = (s16)((slRandom() & 0xFF00) * chatter_left >> 16);
            n = chatter_order[i];
            start_face(faces_won[navigator_who][n]);
            voice_play(n + 68, 0);
            chatter_left--;
            chatter_order[i] = chatter_order[chatter_left];
        }
        break;
    }
    if (navigator_on.moves && lines_with_faces[navigator_on.line] && !line_talking())
        end_line();
}

void start_navigator(void)
{
    s8 *p = (s8 *) (&navigator_on);
    s32 n = 68;
    s32 i;

    for (i = 0; i < n; i++)
        *(p++) = 0;
    chatter_left = 0;
    if (navigator >= 0) {
        navigator_on.on = 0x8000;
        while (time_left < warning_times[navigator_on.warnings])
            navigator_on.warnings++;
        navigator_on.who = stage_log.navigator;
        navigator_on.level = stage_log.level;
        open_voice(navigator);
        slDMACopy(0x20270000, face_colors, 512);
        start_color_fade(1, 1280, 0x1500, 256, 0, 0);
        if (stage != 6 || !second_battle)
            say_line(1, 0);
    }
}

void next_navigator(void)
{
    stop_navigator();
    (*((u16 *)(&navigator)))++;
    if (*((u16 *)(&navigator)) > 6)
        *((u16 *)(&navigator)) = 0;
    navigator_level = 0;
    load_faces((s16)(*((u16 *)(&navigator))));
    start_navigator();
}
