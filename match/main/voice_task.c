/* Voice task */
#include "game.h"

typedef struct { s32 f0; s32 f4; s32 f8; s32 f12; } Of_voice_list;
typedef struct { s32 f0; u8 pad0[168]; s32 f172; } Of_data_060B8000;
typedef struct { s32 x[2]; } Block8;
typedef struct { s32 start, size, samples, unknown_C; } Voice;
extern s32 volatile voice_pcm;
extern Voice voice_list[];
extern s32 data_060B8000[], voice_bytes_read, voice_file, voice_left, voice_samples, voice_samples_played;
extern u16 data_06023B34, voice_count, voice_number;
extern s16 voice_playing, voice_reading, voice_starting, voice_step, voice_wait, section_loading, section_wanted;
extern s32 GFS_Fread(), open_file(), set_cd_buffer_dma(), close_file(), voice_pcm_stop();

s16 voice_open(s8 *name)
{
    s32 *from;

    do {
        voice_file = open_file(name);
    } while (!voice_file);
    set_cd_buffer_dma(voice_file, 0x1000000, 0x1000000);
    do {
    } while (GFS_Fread(voice_file, 1, data_060B8000, 0x1000) < 0);
    from = data_060B8000;
    voice_count = 0;
    while (*from > 0) {
        voice_list[voice_count].start = *(from++);
        voice_list[voice_count].size = *(from++);
        voice_list[voice_count].samples = *(from++);
        voice_list[voice_count].unknown_C = *(from++);
        voice_count++;
    }
    voice_starting = (voice_number = (voice_reading = 0));
    *((u16 *)(&voice_wait)) = (voice_playing = (voice_step = 0));
    data_06023B34 = (voice_bytes_read = (voice_samples = (voice_left = 0)));
    voice_samples_played = 0;
    return voice_count;
}

void voice_close(void)
{
    voice_pcm = voice_pcm_stop(voice_pcm);
    voice_pcm = 0;
    voice_starting = (voice_number = (voice_reading = (*((u16 *)(&voice_wait)) = (voice_playing = 0))));
    data_06023B34 = (voice_bytes_read = (voice_samples = (voice_left = 0)));
    voice_samples_played = 0;
    voice_file = close_file(voice_file);
}

void voice_play(u16 number, s16 frames_to_wait)
{
    if (number < voice_count && !section_wanted && !section_loading) {
        *((s16 *)(&voice_number)) = number;
        voice_starting = 1;
        voice_step = 0;
        voice_wait = frames_to_wait;
    }
}

void voice_stop(void)
{
    *((s16 *)(&voice_number)) = 0;
    voice_starting = -1;
    voice_wait = 0;
    voice_step = 0;
}

s32 voice_status(void)
{
    s32 result;

    result = 0;
    if (voice_playing > 0 && voice_left > 0)
        result = 1;
    if (voice_starting)
        result = -1;
    return result;
}

s32 voice_frames_left(void)
{
    return voice_left;
}

s32 voice_frames_played(void)
{
    s32 voice_samples_played_now;

    voice_samples_played_now = 600;
    if (voice_starting)
        voice_samples_played_now = 0;
    else if (voice_playing)
        voice_samples_played_now = voice_samples_played / 367;
    return voice_samples_played_now;
}
