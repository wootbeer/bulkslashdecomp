/* Talk */
#include "stage.h"

typedef struct { s16 f0; s16 f2; s16 f4; u8 pad0[2]; s16 f8; s16 f10; s16 f12; u8 pad1[2]; s32 f16; s16 f20; s16 f22; s16 f24; s16 f26; s16 f28; s16 f30; s16 f32; s16 f34; s16 f36; s16 f38; s16 f40; s16 f42; s16 f44; s16 f46; s16 f48; s16 f50; s16 f52; s16 f54; s16 f56; s16 f58; u8 pad2[2]; s16 f62; s16 f64; } Of_navigator_on;
extern u8 face_files[], voice_files[], data_060B6A00[];
extern Of_navigator_on navigator_on;
extern s16 data_0605A6C6, data_0605A6E0, no_lines, data_0605A6E6, stage;
extern s8 line_priorities[], palette_changed[];
extern u16 navigator;
extern s32 load_file(), voice_open(), voice_stop(), put_picture_256(), slLocate(), fill_text(), read_section_again(), voice_close();
extern void end_line();

s32 load_faces(which)
    s16 which;
{
    if ((u16)which <= 6)
        load_file((u8 *)face_files + which * 3 * 4, 0x20270000);
}

s32 open_voice(s16 which)
{
    if ((u16)which <= 6)
        voice_open((u8 *)voice_files + which * 3 * 4);
}

void stop_lines(void)
{
    navigator_on.f46 = (navigator_on.f50 = (navigator_on.f48 = 0));
    navigator_on.f52 = (navigator_on.f56 = (navigator_on.f54 = 0));
    voice_stop();
    end_line();
}

s32 get_face_frames(s16 which)
{
    return *((u16 *)(*((u16 *)(which * 2 + 539427330)) + 0x20270200));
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

void start_face(s16 which)
{
    navigator_on.f26 = 1;
    navigator_on.f28 = which;
    navigator_on.f32 = get_face_frames(which);
    navigator_on.f30 = 0;
    navigator_on.f34 = -1;
    navigator_on.f36 = 2;
}

void start_face_at(s16 which, s8 value)
{
    navigator_on.f26 = 1;
    navigator_on.f28 = which;
    navigator_on.f32 = get_face_frames(which) - value;
    navigator_on.f30 = value;
    navigator_on.f34 = -1;
    navigator_on.f36 = 2;
}

void say_line(s16 line_priority2, s16 value4)
{
    s32 value, line_priority, value2;
    s16 value3;

    value = data_0605A6E0;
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
        navigator_on.f46 = line_priority2;
        navigator_on.f48 = line_priority;
        navigator_on.f50 = value4;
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
    load_faces((s16)navigator);
}

void put_kanji(u16 which, s16 *to)
{
    u16 value;

    value = which * 4 + 2944;
    *to = value;
    to[1] = value + 1;
    to[64] = value + 2;
    to[65] = value + 3;
}

void clear_talk_picture(void)
{
    fill_text(slLocate(2, 98), 16, 36, 0);
}
