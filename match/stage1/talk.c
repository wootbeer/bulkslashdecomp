/* Talk */
#include "stage.h"

typedef struct { s16 f0; s16 f2; s16 f4; u8 pad0[2]; s16 f8; s16 f10; s16 f12; u8 pad1[2]; s32 f16; s16 f20; s16 f22; s16 f24; s16 f26; s16 f28; s16 f30; s16 f32; s16 f34; s16 f36; s16 f38; s16 f40; s16 f42; s16 f44; s16 f46; s16 f48; s16 f50; s16 f52; s16 f54; s16 f56; s16 f58; u8 pad2[2]; s16 f62; s16 f64; } Of_navigator_on;
typedef struct { s32 f0; s32 f4; s32 f8; s32 f12; s32 f16; u8 pad0[4]; s16 f24; s16 f26; } Of_data_0605A690;
extern s8 line_priorities[]; extern struct { s16 f0,f2,f4; s16 pad[7]; s16 f20; s16 pad2[8]; s16 f38,f40,f42,f44; } navigator_on; extern s16 data_0605A6C4;
extern s8 data_060596F0[][24], data_060596FC[][4];
extern u8 face_files[], voice_files[], data_060B6A00[];
extern Of_navigator_on navigator_on;
extern s16 data_0605A6C6, data_0605A6CA, data_0605A6E0, no_lines, data_0605A6E6, data_0605A6A8, navigator, navigator_level, stage;
extern s8 line_priorities[], palette_changed[];
extern Of_data_0605A690 data_0605A690;
extern s32 score;
extern s32 load_file(), voice_open(), voice_stop(), voice_frames_left(), put_picture_256(), slLocate(), fill_text(), voice_close();
extern s32 read_section_again();
extern void end_line(), start_face_at(), load_face();

s32 load_faces(navigator)
    s16 navigator;
{
    if ((u16)navigator <= 6)
        load_file((u8 *)face_files + navigator * 3 * 4, 0x20270000);
}

s32 open_voice(navigator)
    s16 navigator;
{
    if ((u16)navigator <= 6)
        voice_open((u8 *)voice_files + navigator * 3 * 4);
}

void start_line(s16 line, s16 argument)
{
    navigator_on.f38 = navigator_on.f40;
    navigator_on.f40 = line;
    navigator_on.f44 = argument;
    navigator_on.f42 = (line_priorities[line] >= 0) ? (line_priorities[line]) : (-line_priorities[line]);
    navigator_on.f2 = (navigator_on.f4 = 0);
    if (line)
        navigator_on.f20 = 1;
    else
        data_0605A6C4 = -1;
}

void stop_lines(void)
{
    navigator_on.f46 = (navigator_on.f50 = (navigator_on.f48 = 0));
    navigator_on.f52 = (navigator_on.f56 = (navigator_on.f54 = 0));
    voice_stop();
    end_line();
}

s32 line_talking(void)
{
    s32 on = 1;
    s32 left;

    if (!navigator_on.f26) {
        left = voice_frames_left();
        if (left > 48)
            start_face_at(navigator_on.f28, data_060596F0[navigator_on.f10][navigator_on.f28]);
        else if (left > 18)
            start_face_at(navigator_on.f28, data_060596FC[navigator_on.f10 * 4 + navigator_on.f10 * 2][navigator_on.f28]);
        else if (left <= 0)
            on = 0;
    }
    return on;
}

s32 get_face_frames(s16 face)
{
    return *((u16 *)(*((u16 *)(face * 2 + 539427330)) + 0x20270200));
}

void open_face_window(void)
{
    if (data_0605A6C6 <= 5) {
        put_picture_256(slLocate(2, 66), 11, 9, 0x5700);
        data_0605A6C6 = 6;
    }
}

void close_face_window(void)
{
    if (data_0605A6C6) {
        data_0605A6C6--;
        fill_text(slLocate(2, (u16)(-data_0605A6C6 + 71)), 1, 9, 0);
        fill_text(slLocate(2, (u16)(data_0605A6C6 + 71)), 1, 9, 0);
    }
}

void start_face(s16 face)
{
    navigator_on.f26 = 1;
    navigator_on.f28 = face;
    navigator_on.f32 = get_face_frames(face);
    navigator_on.f30 = 0;
    navigator_on.f34 = -1;
    navigator_on.f36 = 2;
}

void start_face_at(face, frame)
    s16 face;
    s8 frame;
{
    navigator_on.f26 = 1;
    navigator_on.f28 = face;
    navigator_on.f32 = get_face_frames(face) - frame;
    navigator_on.f30 = frame;
    navigator_on.f34 = -1;
    navigator_on.f36 = 2;
}

s32 face_task(void)
{
    s32 result;

    if (!data_0605A6CA)
        result = 0;
    else if (--navigator_on.f34 <= 0)
        if (--navigator_on.f32 < 0) {
            navigator_on.f26 = 0;
            result = -1;
        } else {
            if (navigator_on.f32)
                navigator_on.f34 = 2;
            else
                navigator_on.f34 = navigator_on.f36;
            load_face(navigator_on.f28, navigator_on.f30);
            navigator_on.f30++;
            result = 1;
        }
    else
        result = 1;
    return result;
}

void say_line(line, argument)
    s16 line;
    s16 argument;
{
    s32 value, line_priority, value2;
    s16 value3;

    value = data_0605A6E0;
    if (value < 0)
        value = -value;
    value3 = value;
    line_priority = line_priorities[line];
    if (line == 6)
        line_priority = (s16)(line_priority - argument);
    value2 = line_priority;
    if (line_priority < 0)
        value2 = -line_priority;
    if (value3 < value2) {
        navigator_on.f46 = line;
        navigator_on.f48 = line_priority;
        navigator_on.f50 = argument;
    }
    if (no_lines) {
        navigator_on.f46 = 0;
        navigator_on.f48 = 0;
        navigator_on.f50 = 0;
    }
}

void player_say_line(s16 line_priority2, s16 value4)
{
    s32 value, line_priority, value2;
    s16 value3;

    value = data_0605A6E6;
    if (value < 0)
        value = -value;
    value3 = value;
    line_priority = line_priorities[line_priority2];
    if (line_priority2 == 6)
        line_priority = (s16)(line_priority - value4);
    value2 = line_priority;
    if (line_priority < 0)
        value2 = -line_priority;
    if (value3 < value2) {
        navigator_on.f52 = line_priority2;
        navigator_on.f54 = line_priority;
        navigator_on.f56 = value4;
    }
    if (no_lines) {
        navigator_on.f52 = 0;
        navigator_on.f54 = 0;
        navigator_on.f56 = 0;
    }
}

void dim_face(s32 which)
{
    s16 *p;
    u16 i;

    p = data_060B6A00;
    if (which)
        for (i = 0; i <= 255; i++) {
            *p |= -0x8000;
            p++;
        }
    else
        for (i = 0; i <= 255; i++) {
            *p &= 0x7FFF;
            p++;
        }
    palette_changed[10] = 1;
    palette_changed[11] = 1;
}

void stop_navigator(void)
{
    if (*((s16 *)((u8 *)(&navigator_on)))) {
        data_0605A6A8 = *((s16 *)((u8 *)((u8 *)(&navigator_on)) + 12));
        *((s16 *)((u8 *)(&navigator_on))) = 0;
    }
    voice_close();
    fill_text(slLocate(2, 66), 11, 9, 0);
    close_face_window();
}

void init_navigator_level(void)
{
    s8 *p = (s8 *) (&data_0605A690);
    s32 n = 28;
    s32 i;

    for (i = 0; i < n; i++)
        *(p++) = 0;
    data_0605A690.f0 = score;
    data_0605A690.f26 = navigator;
    data_0605A690.f24 = navigator_level;
}

void load_talk(s16 which)
{
    if (!which) {
        read_section_again(9);
        open_voice(stage);
    } else
        read_section_again(10);
}

void reload_navigator(void)
{
    voice_close();
    load_faces((s16)(*((u16 *)(&navigator))));
}

void put_kanji(u16 number, s16 *where)
{
    u16 value;

    value = number * 4 + 2944;
    *where = value;
    where[1] = value + 1;
    where[64] = value + 2;
    where[65] = value + 3;
}

void clear_talk_picture(void)
{
    fill_text(slLocate(2, 98), 16, 36, 0);
}
