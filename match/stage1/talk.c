/* Talk */
#include "stage.h"

typedef struct { s16 f0; s16 f2; s16 f4; u8 pad0[2]; s16 f8; s16 f10; s16 f12; u8 pad1[2]; s32 f16; s16 f20; s16 f22; s16 f24; s16 f26; s16 f28; s16 f30; s16 f32; s16 f34; s16 f36; s16 f38; s16 f40; s16 f42; s16 f44; s16 f46; s16 f48; s16 f50; s16 f52; s16 f54; s16 f56; s16 f58; u8 pad2[2]; s16 f62; s16 f64; } Of_navigator_on;
typedef struct { s32 f0; s32 f4; s32 f8; s32 f12; s32 f16; u8 pad0[4]; s16 f24; s16 f26; } Of_data_0605A690;
extern u8 face_files[], voice_files[], data_060B6A00[], *data_0605999C[];
extern Of_navigator_on navigator_on;
extern s8 data_060596FC[][4], data_060596F0[][24], line_priorities[], palette_changed[], data_0605A71B;
extern s16 data_0605A6C6, data_0605A6CA, data_0605A6E0, no_lines, data_0605A6E6, data_0605A6A8, navigator, navigator_level, stage, talk_request;
extern s16 data_0605A714, data_0605A716, data_0605A718, data_0605A73E, data_0605A71C, data_060FFCE2, music_before, second_battle, talk_scene;
extern Of_data_0605A690 data_0605A690;
extern s32 score, data_0605A710;
extern Camera cameras[4];
extern u16 camera_wanted;
extern s32 load_file(), voice_open(), voice_stop(), voice_frames_left(), put_picture_256(), slLocate(), fill_text(), voice_close();
extern s32 read_section_again(), draw_panel_frame(), music_fade_to(), start_color_fade(), start_navigator();
extern void end_line(), start_face_at(), load_face(), kanji_place(), slScrMosaicOn(), slScrPosNbg0(), slScrPosNbg1(), talk_step();
extern s16 draw_kanji_text();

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

void start_face(face)
    s16 face;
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

s32 stop_navigator(void)
{
    if (*((s16 *)((u8 *)(&navigator_on)))) {
        data_0605A6A8 = *((s16 *)((u8 *)((u8 *)(&navigator_on)) + 12));
        *((s16 *)((u8 *)(&navigator_on))) = 0;
    }
    voice_close();
    fill_text(slLocate(2, 66), 11, 9, 0);
    close_face_window();
}

s32 init_navigator_level(void)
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

void draw_kanji(u8 *text, u8 *to)
{
    struct 
{ s32 row; s32 column; } at;
    u8 *dot;
    u16 *font;
    s32 x, y, bit;
    u8 pair, first, second;
    u32 code;

    first = *(text++);
    second = *text;
    code = (first << 8) | second;
    at.row = code >> 8;
    at.column = code - (at.row << 8);
    kanji_place(&at.row, &at.column);
    font = (u16 *)(((at.row - 33) * 94 + (at.column - 33)) * 32 + 0x200000);
    for (y = 0; y < 16; y++) {
        bit = 0x8000;
        for (x = 0; x < 16; x++) {
            dot = to + (x % 8 >> 1) + ((x & 0xFFF8) << 2) + (y % 8 << 2) + ((y & 0xFFF8) << 3);
            if (*font & bit)
                if (!((x % 8) & 1))
                    pair = 0xF0;
                else
                    *dot = pair | 15;
            else if (!((x % 8) & 1))
                pair = 0;
            else
                *dot = pair;
            bit >>= 1;
        }
        font++;
    }
}

void put_kanji(number, where)
    u16 number;
    s16 *where;
{
    u16 value;

    value = number * 4 + 2944;
    *where = value;
    where[1] = value + 1;
    where[64] = value + 2;
    where[65] = value + 3;
}

s32 get_talk_frames(picture)
    s16 picture;
{
    s16 *head = (s16 *) 0x20270006;

    data_0605A710 = (head[0] << 16) + (u16)head[1];
    return *((u16 *)(*((u16 *)(picture * 2 + 0x2027000A)) + 0x20270000));
}

void clear_talk_picture(void)
{
    fill_text(slLocate(2, 98), 16, 36, 0);
}

void talk_task(void)
{
    s32 length;

    if (talk_request > 0) {
        talk_request |= 0x8000;
        stop_navigator();
        if (*((s8 *)(&talk_request) + 1) >= 0) {
            load_talk(0);
            start_color_fade(1, 0xE00, 0x1500, 256, 0, 0);
        } else {
            load_talk(1);
            start_color_fade(1, 0xF00, 0x1500, 256, 0, 0);
        }
        fill_text(slLocate(0, 32), 28, 40, 0);
        if (data_0605A71B >= 0) {
            music_fade_to(1, 16);
            data_0605A718 = 0;
            data_0605A716 = 0;
            slScrMosaicOn(2);
            draw_kanji_text(data_0605999C[stage], 0x25E77000);
            put_picture_256(slLocate(2, 98), 16, 36, 0x5700);
        } else {
            data_0605A718 = 6;
            length = draw_kanji_text(data_0605999C[7], 0x25E77000);
            data_0605A73E = length;
        }
        data_0605A71C = get_talk_frames(data_0605A716);
        data_0605A714 = 0;
        camera_wanted = 1;
        cameras[1].position.x = cameras[0].position.x;
        cameras[1].position.y = cameras[0].position.y;
        cameras[1].position.z = cameras[0].position.z;
        cameras[1].pitch = cameras[0].pitch;
        cameras[1].yaw = cameras[0].yaw;
        cameras[1].roll = cameras[0].roll;
        cameras[1].distance = cameras[0].distance;
        cameras[1].height = cameras[0].height;
        talk_scene = 1;
    }
    slScrPosNbg0(0, 0x1000000);
    slScrPosNbg1(0, 0x1000000);
    talk_step();
    if (!talk_request) {
        camera_wanted = 0;
        slScrPosNbg0(0, 0);
        slScrPosNbg1(0, 0);
        data_060FFCE2 = 0;
        reload_navigator();
        start_color_fade(1, 0x500, 0x1500, 256, 0, 0);
        start_navigator();
        if (stage != 6 || !second_battle)
            music_fade_to(music_before, 16);
        clear_talk_picture();
        fill_text(slLocate(0, 32), 28, 40, 0);
        fill_text(slLocate(0, 96), 28, 40, 0);
        draw_panel_frame();
        talk_scene = 0;
    }
}
