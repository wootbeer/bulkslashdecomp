/* by itself: its declarations differ from the others' */
#include "stage.h"
#define ABS(x) ((x) >= 0 ? (x) : -(x))
#define INT(x) ((s16)((x) >> 16))
extern s16 stage, highest_y;
typedef struct { s16 f0; s16 f2; s16 f4; u8 pad0[2]; s16 f8; s16 f10; s16 f12; u8 pad1[2]; s32 f16; s16 f20; s16 f22; s16 f24; s16 f26; s16 f28; s16 f30; s16 f32; s16 f34; s16 f36; s16 f38; s16 f40; s16 f42; s16 f44; s16 f46; s16 f48; s16 f50; s16 f52; s16 f54; s16 f56; s16 f58; u8 pad2[2]; s16 f62; s16 f64; } Of_navigator_on;
extern Player player;
extern s32 data_0605A6A0;
extern s32 frames_as_plane;
extern s32 frames_as_robot;
extern s32 frames_played;
extern void close_face_window();
extern void dim_face();
extern s32 face_task();
extern void line_task();
extern void open_face_window();
extern void say_line();
extern s32 slRandom();
extern void start_line();
extern s32 voice_stop();
extern struct { s16 on, frames, unknown_04[2], voice, unknown_0A[3]; s32 silence; s16 dim, face, lit, unknown_1A[7], line_on, line_level, unknown_2C, line, level, number, saying, unknown_36, say_number, unknown_3A[2], warnings, chatter; } navigator_on;
extern struct { s32 score; u32 played, as_robot, as_plane, hits; } data_0605A690;
extern s16 no_lines, line, line_wanted, data_0605A6C4, data_0605A6C8, data_0605A6F0, data_0605EFA4, second_battle;
extern u16 pad_now[];
extern s32 data_060597AC[], time_left;
void navigator_task(void)
{
    s16 start;

    if (!navigator_on.on)
        return;
    if (no_lines) {
        if (navigator_on.voice)
            voice_stop();
        return;
    }
    if (data_0605A6C4) {
        if (data_0605A6C4 > 0) {
            open_face_window();
            data_0605A6C4 = 0;
        } else {
            close_face_window();
            if (!navigator_on.face)
                navigator_on.dim = 0;
        }
    }
    say_line(navigator_on.saying, navigator_on.say_number);
    navigator_on.saying = navigator_on.say_number = navigator_on.unknown_36 = 0;
    if (navigator_on.line) {
        start = 0;
        if (!navigator_on.line_on)
            start = 1;
        else if (navigator_on.level >= 0) {
            if (navigator_on.level > navigator_on.line_level)
                start = 1;
            else
                start = -1;
        } else {
            if (line == 17)
                start = 1;
            if (line == 9 || line == 11 || line == 15) {
                if (line_wanted == 2)
                    start = 1;
                if (line_wanted == 9)
                    start = -1;
            }
        }
        if (start) {
            if (start > 0)
                start_line(navigator_on.line, navigator_on.number);
            navigator_on.line = navigator_on.number = navigator_on.level = 0;
        }
    }
    if (!(~pad_now[0] & 0xFFF8)) {
        if (data_0605A6F0 < 512)
            data_0605A6F0++;
    } else
        data_0605A6F0 = 0;
    if (navigator_on.line_on) {
        line_task();
        navigator_on.silence = 0;
        navigator_on.chatter = 0;
    } else {
        if (!navigator_on.line && time_left < data_060597AC[navigator_on.warnings]) {
            say_line(16, 0);
            navigator_on.warnings++;
        }
        if (!second_battle && navigator_on.warnings < 3 && navigator_on.silence > 192 && !(navigator_on.silence & 7) && navigator_on.chatter > 64 && slRandom() < 0x2000)
            say_line(17, 0);
    }
    face_task();
    if (data_0605A6C8) {
        data_0605A6C8--;
        if (!data_0605A6C8)
            dim_face(0);
    }
    if (navigator_on.dim) {
        if (navigator_on.dim > 0) {
            if (navigator_on.lit)
                dim_face(0);
            data_0605A6C8 = 0;
        } else {
            if (!data_0605A6C8)
                dim_face(1);
            data_0605A6C8 = 8;
        }
    }
    navigator_on.frames++;
    navigator_on.silence++;
    if (data_0605A690.played < 0x10000)
        data_0605A690.played++;
    if (!player.form) {
        if (data_0605A690.as_robot < 0x10000)
            data_0605A690.as_robot++;
    } else if (data_0605A690.as_plane < 0x10000)
        data_0605A690.as_plane++;
    start = data_0605EFA4;
    if (start > 3)
        data_0605A690.hits += start;
    if (data_0605A690.hits > 0x10000)
        data_0605A690.hits = 0x10000;
}
