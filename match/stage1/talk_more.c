/* Talk more */
#include "stage.h"

typedef struct { s16 on, frames, moves, unknown_06, voice, pose, unknown_0C[2]; s32 silence; s16 dim, face, lit, posing, unknown_1C[4], mouth, unknown_26, line_on, line_level, choice, line, level, number, saying, unknown_36, say_number, blinks, unknown_3C, warnings, chatter; } Navigator;
typedef struct { s16 f0; s16 f2; s16 f4; u8 pad0[2]; s16 f8; s16 f10; s16 f12; u8 pad1[2]; s32 f16; s16 f20; s16 f22; s16 f24; s16 f26; s16 f28; s16 f30; s16 f32; s16 f34; s16 f36; s16 f38; s16 f40; s16 f42; s16 f44; s16 f46; s16 f48; s16 f50; s16 f52; s16 f54; s16 f56; s16 f58; u8 pad2[2]; s16 f62; s16 f64; } Of_navigator_on;
typedef struct { s32 f0; s32 f4; s32 f8; s32 f12; s32 f16; u8 pad0[4]; s16 f24; s16 f26; } Of_data_0605A690;
extern struct { s32 score; u32 played, as_robot, as_plane, hits; } data_0605A690;
extern s16 stage, navigator_mood, navigator_who, line, line_argument, target, targets_left, target_direction, player_energy, data_0605A680;
extern s16 data_0605A6B4, data_0605A6C4, data_0605A6CA, data_0605A6D6, navigator, second_battle, navigator_level;
extern Navigator navigator_on;
extern Player player;
extern u8 data_060598A0[], data_060598A8[], data_060598B0[], data_060598B8[], data_060598D0[], data_060598D8[][3], data_060598F0[][6];
extern u8 data_06059920[], data_06059928[], data_06059930[], data_06059938[][4], data_06059958[], data_06059960[], data_06059968[];
extern u8 data_06059970[][6], data_0605A6F8[], data_060B4A00[];
extern s8 data_0605988C[], data_060598C0[][2];
extern s32 data_060597AC[], time_left;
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
    wait = data_0605A6B4;
    if (!wait)
        data_0605A6B4++;
    switch (line) {
    case 1:
        if (!wait) {
            if (navigator_on.pose == 6 && !level) {
                start_face(11);
                navigator_on.mouth = 16;
            } else {
                start_face(0);
                voice_play(level, 0);
            }
            target = -1;
        }
        break;
    case 2:
        if (!wait) {
            start_face(data_060598A0[navigator_who]);
            voice_play(data_060598A8[stage] + 3, 0);
        }
        if (!line_talking())
            start_line(14, 0);
        break;
    case 3:
        if (!wait)
            if (!navigator_on.choice) {
                start_face(data_060598B0[navigator_on.pose]);
                voice_play(6, 0);
            } else {
                start_face(data_060598B8[navigator_who]);
                voice_play(7, 0);
            }
        else if (!navigator_on.choice && navigator_on.pose == 5 && navigator_on.moves == 1 && !navigator_on.posing) {
            start_face(3);
            navigator_on.moves++;
        }
        break;
    case 4:
        switch (wait) {
        case 0:
            start_face(data_060598C0[navigator_who][0]);
            voice_play(8, 0);
            break;
        case 1:
            if (!navigator_on.posing) {
                navigator_on.moves++;
                n = data_060598C0[navigator_on.pose][1];
                if (n >= 0) {
                    start_face(n);
                    voice_play(9, 0);
                }
            }
            break;
        case 2:
            if (!data_0605A6CA)
                end_line();
            break;
        }
        break;
    case 5:
        if (!wait) {
            navigator_on.line_level = 99;
            first = data_060598D0[navigator_on.pose];
            start_face((navigator_on.choice & 255) + first);
            voice_play((navigator_on.choice & 255) + 10, 0);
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
            start_face(data_060598D8[navigator_who][n]);
            voice_play(n + 13, 0);
        }
        break;
    case 7:
        if (!wait) {
            navigator_on.line_level--;
            start_face(data_060598F0[navigator_on.pose][navigator_on.choice]);
            voice_play(navigator_on.choice + 16, 0);
        }
        break;
    case 8:
        if (!wait)
            if (!navigator_on.choice) {
                start_face(data_06059920[navigator_on.pose]);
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
        else if (navigator_on.pose == 3 && navigator_on.frames == 270)
            start_face(10);
        break;
    case 9:
        if (!wait)
            if (navigator_on.choice) {
                start_face(1);
                navigator_on.mouth = 2;
                voice_play(23, 0);
            } else
                data_0605A6CA = 0;
        if (!line_talking()) {
            n = 11;
            if (level > 1)
                n = 15;
            start_line(n, 0);
            data_0605A6C4 = 0;
        }
        break;
    case 10:
        if (!wait) {
            start_face(data_06059928[navigator_on.pose]);
            voice_play(navigator_on.choice + 24, 0);
        }
        break;
    case 11:
        if (!wait) {
            navigator_on.dim = 1;
            start_face(data_06059930[navigator_on.pose]);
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
            if (navigator_on.line == 6)
                navigator_on.line = (navigator_on.number = (navigator_on.level = 0));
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
            if (data_0605A6D6 == 5 || data_0605A6D6 == 12) {
                n = (slRandom() & 0xFFFF) * 3 >> 16;
                if (player_energy < 256)
                    n = 3;
            } else
                n = line_argument;
            start_face(data_06059938[navigator_who][n]);
            voice_play(n + 39, 0);
        }
        if (navigator_on.line == 6)
            navigator_on.line = (navigator_on.number = (navigator_on.level = 0));
        break;
    case 14:
        switch (wait) {
        case 0:
            if (targets_left) {
                start_face(data_06059958[navigator_on.pose]);
                navigator_on.mouth = 2;
                voice_play(43, 0);
            } else
                end_line();
            break;
        case 1:
            if (!status) {
                data_0605A6B4++;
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
            i = data_06059960[navigator_on.pose];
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
            start_face(data_06059968[navigator_who]);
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
            if (data_0605A680 <= 0) {
                for (i = 0; i < 8; i++)
                    data_0605A6F8[i] = i;
                data_0605A680 = n;
            }
            i = (s16)((slRandom() & 0xFF00) * data_0605A680 >> 16);
            n = data_0605A6F8[i];
            start_face(data_06059970[navigator_who][n]);
            voice_play(n + 68, 0);
            data_0605A680--;
            data_0605A6F8[i] = data_0605A6F8[data_0605A680];
        }
        break;
    }
    if (navigator_on.moves && data_0605988C[navigator_on.line_on] && !line_talking())
        end_line();
}

void start_navigator(void)
{
    s8 *p = (s8 *) ((Of_navigator_on *) (&navigator_on));
    s32 n = 68;
    s32 i;

    for (i = 0; i < n; i++)
        *(p++) = 0;
    data_0605A680 = 0;
    if (navigator >= 0) {
        (*((Of_navigator_on *)(&navigator_on))).f0 = 0x8000;
        while (time_left < data_060597AC[(*((Of_navigator_on *)(&navigator_on))).f62])
            (*((Of_navigator_on *)(&navigator_on))).f62++;
        (*((Of_navigator_on *)(&navigator_on))).f10 = (*((Of_data_0605A690 *)(&data_0605A690))).f26;
        (*((Of_navigator_on *)(&navigator_on))).f12 = (*((Of_data_0605A690 *)(&data_0605A690))).f24;
        open_voice(navigator);
        slDMACopy(0x20270000, data_060B4A00, 512);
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
