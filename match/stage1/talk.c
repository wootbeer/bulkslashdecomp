/* Talk */
#include "stage.h"

typedef struct { s16 f0; s16 f2; s16 f4; u8 pad0[2]; s16 f8; s16 f10; s16 f12; u8 pad1[2]; s32 f16; s16 f20; s16 f22; s16 f24; s16 f26; s16 f28; s16 f30; s16 f32; s16 f34; s16 f36; s16 f38; s16 f40; s16 f42; s16 f44; s16 f46; s16 f48; s16 f50; s16 f52; s16 f54; s16 f56; s16 f58; u8 pad2[2]; s16 f62; s16 f64; } Of_navigator_on;
extern u8 face_files[], voice_files[], face_colors_shown[], *talk_texts[];
extern s8 line_priorities[], face_talk_frames_moving[][4], face_talk_frames[][24], palette_changed[], talk_request_low;
extern Navigator navigator_on;
extern s16 last_boss_talk_step, no_lines, stage, line, line_wanted, chain_count_ended, second_battle, stage_log_level, navigator, navigator_level;
extern s16 items_made, items_taken, player_energy, talk_request, talk_picture_part, talk_picture, talk_state, talk_length, talk_wait, VDP2_MZCTL;
extern s16 music_before, talk_scene;
extern Player player;
extern StageLog stage_log;
extern u16 pad_now[], camera_wanted;
extern s32 warning_times[], time_left, score, talk_file_head;
extern Camera cameras[4];
extern s32 load_file(), voice_open(), voice_stop(), voice_frames_left(), slTransferEntry(), put_picture_256(), slLocate(), fill_text();
extern s32 slRandom(), voice_close(), slDivFX(), read_section_again(), draw_panel_frame(), music_fade_to(), start_color_fade(), start_navigator();
extern void start_face_at(), slDMACopy(), slDMAWait(), line_task(), kanji_place(), slScrMosaicOn(), slScrPosNbg0(), slScrPosNbg1(), talk_step();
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

void start_line(line2, argument)
    s16 line2;
    s16 argument;
{
    navigator_on.last_line = navigator_on.line;
    navigator_on.line = line2;
    navigator_on.line_choice = argument;
    navigator_on.line_priority = (line_priorities[line2] >= 0) ? (line_priorities[line2]) : (-line_priorities[line2]);
    navigator_on.frames = (navigator_on.moves = 0);
    if (line2)
        navigator_on.dim = 1;
    else
        navigator_on.dim = -1;
}

void end_line(void)
{
    (*((Of_navigator_on *)(&navigator_on))).f38 = 0;
    (*((Of_navigator_on *)(&navigator_on))).f40 = 0;
    (*((Of_navigator_on *)(&navigator_on))).f44 = 0;
    (*((Of_navigator_on *)(&navigator_on))).f42 = 0;
    (*((Of_navigator_on *)(&navigator_on))).f2 = ((*((Of_navigator_on *)(&navigator_on))).f4 = 0);
    if (!(*((Of_navigator_on *)(&navigator_on))).f46 && !(*((Of_navigator_on *)(&navigator_on))).f52)
        (*((Of_navigator_on *)(&navigator_on))).f20 = -1;
}

void stop_lines(void)
{
    navigator_on.asked = (navigator_on.asked_choice = (navigator_on.asked_priority = 0));
    navigator_on.said = (navigator_on.said_choice = (navigator_on.said_priority = 0));
    voice_stop();
    end_line();
}

s32 line_talking(void)
{
    s32 on = 1;
    s32 left;

    if (!navigator_on.posing) {
        left = voice_frames_left();
        if (left > 48)
            start_face_at(navigator_on.pose, face_talk_frames[navigator_on.who][navigator_on.pose]);
        else if (left > 18)
            start_face_at(navigator_on.pose, face_talk_frames_moving[navigator_on.who * 4 + navigator_on.who * 2][navigator_on.pose]);
        else if (left <= 0)
            on = 0;
    }
    return on;
}

s32 get_face_frames(s16 face)
{
    return *((u16 *)(*((u16 *)(face * 2 + 539427330)) + 0x20270200));
}

void load_face(s16 face, s16 frame)
{
    u8 *base;
    u8 *list;
    u16 *p;
    s8 *from;
    s8 *to;
    s32 count, n, i, run;

    list = (u8 *)((u16 *)0x20270202)[face];
    base = (u8 *)0x20270200;
    list += (s32)base;
    p = (u16 *)(list + frame * 6 + 4);
    from = (s8 *)(*(p++) << 16);
    from += (s32)(base + *p);
    if (!(*((u16 *)(list + frame * 6 + 2)))) {
        slDMAWait();
        slDMACopy(from, 0x26090000, 0x18C0);
        slTransferEntry(0x26090000, 0x25E6E000, 0x18C0);
    } else {
        to = (s8 *)0x26090000;
        do {
            if (*from < 0) {
                count = (*(from++) & 127) + 1;
                for (n = 0; n < count;) {
                    if (*from < 0) {
                        run = (*(from++) & 127) + 1;
                        n++;
                        for (i = 0; i < run; i++)
                            *(to++) = *from;
                        from++;
                        n++;
                    } else {
                        run = *(from++) + 1;
                        n++;
                        for (i = 0; i < run; i++) {
                            *(to++) = *(from++);
                            n++;
                        }
                    }
                }
            } else
                to += *(from++) + 1;
        } while ((u32)to < 0x260918C0);
        slTransferEntry(0x26090000, 0x25E6E000, 0x18C0);
    }
}

void open_face_window(void)
{
    if (last_boss_talk_step <= 5) {
        put_picture_256(slLocate(2, 66), 11, 9, 0x5700);
        last_boss_talk_step = 6;
    }
}

void close_face_window(void)
{
    if (last_boss_talk_step) {
        last_boss_talk_step--;
        fill_text(slLocate(2, (u16)(-last_boss_talk_step + 71)), 1, 9, 0);
        fill_text(slLocate(2, (u16)(last_boss_talk_step + 71)), 1, 9, 0);
    }
}

void start_face(face)
    s16 face;
{
    navigator_on.posing = 1;
    navigator_on.pose = face;
    navigator_on.pose_frames = get_face_frames(face);
    navigator_on.pose_frame = 0;
    navigator_on.pose_wait = -1;
    navigator_on.pose_delay = 2;
}

void start_face_at(face, frame)
    s16 face;
    s8 frame;
{
    navigator_on.posing = 1;
    navigator_on.pose = face;
    navigator_on.pose_frames = get_face_frames(face) - frame;
    navigator_on.pose_frame = frame;
    navigator_on.pose_wait = -1;
    navigator_on.pose_delay = 2;
}

s32 face_task(void)
{
    s32 result;

    if (!navigator_on.posing)
        result = 0;
    else if (--navigator_on.pose_wait <= 0)
        if (--navigator_on.pose_frames < 0) {
            navigator_on.posing = 0;
            result = -1;
        } else {
            if (navigator_on.pose_frames)
                navigator_on.pose_wait = 2;
            else
                navigator_on.pose_wait = navigator_on.pose_delay;
            load_face(navigator_on.pose, navigator_on.pose_frame);
            navigator_on.pose_frame++;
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
    s32 asked_priority2, line_priority, value;
    s16 value2;

    asked_priority2 = navigator_on.asked_priority;
    if (asked_priority2 < 0)
        asked_priority2 = -asked_priority2;
    value2 = asked_priority2;
    line_priority = line_priorities[line];
    if (line == 6)
        line_priority = (s16)(line_priority - argument);
    value = line_priority;
    if (line_priority < 0)
        value = -line_priority;
    if (value2 < value) {
        navigator_on.asked = line;
        navigator_on.asked_priority = line_priority;
        navigator_on.asked_choice = argument;
    }
    if (no_lines) {
        navigator_on.asked = 0;
        navigator_on.asked_priority = 0;
        navigator_on.asked_choice = 0;
    }
}

void player_say_line(s16 line_priority2, s16 said_choice2)
{
    s32 said_priority2, line_priority, value;
    s16 value2;

    said_priority2 = navigator_on.said_priority;
    if (said_priority2 < 0)
        said_priority2 = -said_priority2;
    value2 = said_priority2;
    line_priority = line_priorities[line_priority2];
    if (line_priority2 == 6)
        line_priority = (s16)(line_priority - said_choice2);
    value = line_priority;
    if (line_priority < 0)
        value = -line_priority;
    if (value2 < value) {
        navigator_on.said = line_priority2;
        navigator_on.said_priority = line_priority;
        navigator_on.said_choice = said_choice2;
    }
    if (no_lines) {
        navigator_on.said = 0;
        navigator_on.said_priority = 0;
        navigator_on.said_choice = 0;
    }
}

void dim_face(which)
    s32 which;
{
    s16 *face_colors_shown_now;
    u16 i;

    face_colors_shown_now = face_colors_shown;
    if (which)
        for (i = 0; i <= 255; i++) {
            *face_colors_shown_now |= -0x8000;
            face_colors_shown_now++;
        }
    else
        for (i = 0; i <= 255; i++) {
            *face_colors_shown_now &= 0x7FFF;
            face_colors_shown_now++;
        }
    palette_changed[10] = 1;
    palette_changed[11] = 1;
}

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
    if (navigator_on.dim)
        if (navigator_on.dim > 0) {
            open_face_window();
            navigator_on.dim = 0;
        } else {
            close_face_window();
            if (!navigator_on.face)
                navigator_on.dim = 0;
        }
    say_line(navigator_on.said, navigator_on.said_choice);
    navigator_on.said = (navigator_on.said_choice = (navigator_on.said_priority = 0));
    if (navigator_on.asked) {
        start = 0;
        if (!navigator_on.line)
            start = 1;
        else if (navigator_on.asked_priority >= 0)
            if (navigator_on.asked_priority > navigator_on.line_priority)
                start = 1;
            else
                start = -1;
        else {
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
                start_line(navigator_on.asked, navigator_on.asked_choice);
            navigator_on.asked = (navigator_on.asked_choice = (navigator_on.asked_priority = 0));
        }
    }
    if (!(~pad_now[0] & 0xFFF8)) {
        if (navigator_on.chatter < 512)
            navigator_on.chatter++;
    } else
        navigator_on.chatter = 0;
    if (navigator_on.line) {
        line_task();
        navigator_on.silence = 0;
        navigator_on.chatter = 0;
    } else {
        if (!navigator_on.asked && time_left < warning_times[navigator_on.warnings]) {
            say_line(16, 0);
            navigator_on.warnings++;
        }
        if (!second_battle && navigator_on.warnings < 3 && navigator_on.silence > 192 && !(navigator_on.silence & 7) && navigator_on.chatter > 64 && slRandom() < 0x2000)
            say_line(17, 0);
    }
    face_task();
    if (navigator_on.lit) {
        navigator_on.lit--;
        if (!navigator_on.lit)
            dim_face(0);
    }
    if (navigator_on.dim)
        if (navigator_on.dim > 0) {
            if (navigator_on.lit)
                dim_face(0);
            navigator_on.lit = 0;
        } else {
            if (!navigator_on.lit)
                dim_face(1);
            navigator_on.lit = 8;
        }
    navigator_on.frames++;
    navigator_on.silence++;
    if (stage_log.played < 0x10000)
        stage_log.played++;
    if (!player.form) {
        if (stage_log.as_robot < 0x10000)
            stage_log.as_robot++;
    } else if (stage_log.as_plane < 0x10000)
        stage_log.as_plane++;
    start = chain_count_ended;
    if (start > 3)
        stage_log.hits += start;
    if (stage_log.hits > 0x10000)
        stage_log.hits = 0x10000;
}

s32 stop_navigator(void)
{
    if (navigator_on.on) {
        stage_log_level = navigator_on.level;
        navigator_on.on = 0;
    }
    voice_close();
    fill_text(slLocate(2, 66), 11, 9, 0);
    close_face_window();
}

s32 init_navigator_level(void)
{
    s8 *p = (s8 *) (&stage_log);
    s32 n = 28;
    s32 i;

    for (i = 0; i < n; i++)
        *(p++) = 0;
    stage_log.score = score;
    stage_log.navigator = navigator;
    stage_log.level = navigator_level;
}

s16 raise_navigator_level(void)
{
    s16 before;
    s32 raised, step, ratio;

    if (navigator < 0)
        return 0;
    before = navigator_level;
    switch (navigator) {
    case 0:
        step = 0x1000;
        if (navigator_level > 0x2000)
            step = 0xC00;
        if (stage_log.as_robot > stage_log.as_plane)
            navigator_level += step;
        else {
            ratio = slDivFX(stage_log.as_plane << 8, stage_log.as_robot << 8);
            navigator_level += (u32)(ratio * (step >> 1)) >> 16;
        }
        break;
    case 1:
        ratio = score - stage_log.score;
        step = (navigator_level > 0x2000) ? (40000) : (30000);
        if (ratio > step)
            navigator_level += 0xC00;
        else if (step > 0) {
            step <<= 12;
            ratio <<= 12;
            ratio = slDivFX(step, ratio);
            navigator_level += (u32)(ratio * 0x800) >> 16;
        }
        break;
    case 2:
        step = 0xC00;
        if (navigator_level > 0x2000)
            step = 0x800;
        if (stage_log.as_plane > stage_log.as_robot)
            navigator_level += step;
        else {
            ratio = slDivFX(stage_log.as_robot << 8, stage_log.as_plane << 8);
            navigator_level += (u32)(ratio * (step >> 1)) >> 16;
        }
        break;
    case 3:
        step = (navigator_level > 0x2000) ? (0xC00) : (0x800);
        if (time_left > 0x3137)
            navigator_level += step;
        else {
            ratio = slDivFX(0x46500000, time_left << 16);
            navigator_level += (u32)(ratio * step) >> 16;
        }
        break;
    case 4:
        if (items_taken > 20 && items_made >= items_taken) {
            step = (navigator_level > 0x2000) ? (0xC00) : (0x800);
            ratio = slDivFX(items_made << 16, items_taken << 16);
            if (ratio > 0xBFFF)
                navigator_level += step;
            else
                navigator_level += (u32)(ratio * step) >> 16;
        }
        break;
    case 5:
        step = (navigator_level > 0x2000) ? (0xC00) : (0x800);
        ratio = slDivFX(0x10000000, player_energy << 16);
        if (ratio > 0xC000)
            navigator_level += step;
        else
            navigator_level += (u32)(ratio * step) >> 16;
        break;
    case 6:
        step = (navigator_level > 0x2000) ? (0xC00) : (0x800);
        if (stage_log.hits > 50)
            navigator_level += step;
        else if (stage_log.hits) {
            ratio = slDivFX(0x400000, stage_log.hits << 16);
            navigator_level += (u32)(ratio * step) >> 16;
        }
        break;
    }
    if (navigator_level > 0x4000)
        navigator_level = 0x4000;
    raised = 0;
    if ((s16)(before & 0x2000) != (s16)(navigator_level & 0x2000))
        raised = 1;
    return raised;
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
    struct { s32 row; s32 column; } at;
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

    talk_file_head = (head[0] << 16) + (u16)head[1];
    return *((u16 *)(*((u16 *)(picture * 2 + 0x2027000A)) + 0x20270000));
}

void load_talk_picture(which, frame)
    s16 which;
    s16 frame;
{
    u8 *base;
    u8 *list;
    u16 *p;
    s8 *from;
    s8 *to;
    s16 count, n, i, run;
    s8 value;

    list = (u8 *)((u16 *)0x2027000A)[which];
    base = (u8 *)0x20270000;
    list += (s32)base;
    p = (u16 *)(list + frame * 6 + 4);
    from = (s8 *)(*(p++) << 16);
    from += (s32)(base + *p);
    n = *((s16 *)(list + frame * 6 + 2));
    if (n >= 0)
        if (!n) {
            slDMAWait();
            slDMACopy(from, 0x25E6E000, talk_file_head);
        } else {
            to = (s8 *)0x25E6E000;
            do {
                count = *((u8 *)from) + 1;
                value = from[1];
                for (n = 0; n < count; n++)
                    *(to++) = value;
                from += 2;
            } while ((u32)to < (u32)(talk_file_head + 0x25E6E000));
        }
    else {
        to = (s8 *)0x25E6E000;
        do {
            if (*from < 0) {
                count = (s8)(*(from++) & 127) + 1;
                for (n = 0; n < count;) {
                    if (*from < 0) {
                        run = (s8)(*(from++) & 127) + 1;
                        n++;
                        for (i = 0; i < run; i++)
                            *(to++) = *from;
                        from++;
                        n++;
                    } else {
                        run = *(from++) + 1;
                        n++;
                        for (i = 0; i < run; i++) {
                            *(to++) = *(from++);
                            n++;
                        }
                    }
                }
            } else
                to += *(from++) + 1;
        } while ((u32)to < (u32)(talk_file_head + 0x25E6E000));
    }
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
        if (talk_request_low >= 0) {
            music_fade_to(1, 16);
            talk_state = 0;
            talk_picture = 0;
            slScrMosaicOn(2);
            draw_kanji_text(talk_texts[stage], 0x25E77000);
            put_picture_256(slLocate(2, 98), 16, 36, 0x5700);
        } else {
            talk_state = 6;
            length = draw_kanji_text(talk_texts[7], 0x25E77000);
            talk_length = length;
        }
        talk_wait = get_talk_frames(talk_picture);
        talk_picture_part = 0;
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
        VDP2_MZCTL = 0;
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
