/* Voice task */
#include "game.h"

typedef struct { s32 volume, pan; } SoundMap;
extern s32 volatile voice_pcm;
extern void *PCM_CreateMemHandle();
extern Voice voice_list[];
extern s32 file_buffer[], voice_bytes_read, voice_file, voice_left, voice_samples, voice_samples_played, voice_pcm_setup[];
extern u16 voice_block, voice_count, voice_number;
extern s16 voice_playing, voice_reading, voice_starting, voice_step, voice_wait, sound_map, section_loading, section_wanted;
extern SoundMap sound_map_mix[];
extern s8 SynchConst;
extern s32 GFS_Fread(), open_file(), set_cd_buffer_dma(), close_file(), voice_pcm_stop(), GFS_NwCdRead(), GFS_NwExecOne(), GFS_NwFread();
extern s32 GFS_NwStop(), GFS_Seek(), PCM_GetPlayStatus(), PCM_GetTime();
extern void GFS_NwGetStat(), PCM_DestroyMemHandle(), PCM_NotifyWriteSize(), PCM_SetVolume(), PCM_Start(), PCM_Stop(), voice_pcm_task();

s16 voice_open(s8 *name)
{
    s32 *from;

    do {
        voice_file = open_file(name);
    } while (!voice_file);
    set_cd_buffer_dma(voice_file, 0x1000000, 0x1000000);
    do {
    } while (GFS_Fread(voice_file, 1, file_buffer, 0x1000) < 0);
    from = file_buffer;
    voice_count = 0;
    while (*from > 0) {
        voice_list[voice_count].start = *(from++);
        voice_list[voice_count].sectors = *(from++);
        voice_list[voice_count].size = *(from++);
        voice_list[voice_count].samples = *(from++);
        voice_count++;
    }
    voice_starting = (voice_number = (voice_reading = 0));
    *((u16 *)(&voice_wait)) = (voice_playing = (voice_step = 0));
    voice_block = (voice_bytes_read = (voice_samples = (voice_left = 0)));
    voice_samples_played = 0;
    return voice_count;
}

void voice_close(void)
{
    voice_pcm = voice_pcm_stop(voice_pcm);
    voice_pcm = 0;
    voice_starting = (voice_number = (voice_reading = (*((u16 *)(&voice_wait)) = (voice_playing = 0))));
    voice_block = (voice_bytes_read = (voice_samples = (voice_left = 0)));
    voice_samples_played = 0;
    voice_file = close_file(voice_file);
}

void voice_task(void)
{
    u8 *to;
    s32 status, bytes, time, done, size;

    voice_samples_played = 0;
    if (voice_starting && voice_file)
        switch (voice_step) {
        case 0:
            if (*((void * volatile *)(&voice_pcm)))
                PCM_Stop(*((void * volatile *)(&voice_pcm)));
            GFS_NwStop(voice_file);
            GFS_NwExecOne(voice_file);
            voice_step++;
            break;
        case 1:
            if (*((void * volatile *)(&voice_pcm)))
                break;
            if (voice_starting < 0) {
                voice_step = 0;
                voice_starting = 0;
                return;
            }
            voice_step++;
        case 2:
            GFS_NwGetStat(voice_file, &status, &bytes);
            if (status)
                return;
            voice_reading = 1;
            voice_block = 0;
            *((u32 *)(&voice_bytes_read)) = 0;
            voice_samples = voice_list[voice_number].samples;
            voice_left = voice_samples / 367;
            voice_step++;
        case 3:
            if (GFS_Seek(voice_file, voice_list[voice_number].start, 0) < 0)
                return;
            voice_step++;
        case 4:
            if (GFS_NwCdRead(voice_file, voice_list[voice_number].sectors) < 0)
                return;
            voice_step++;
        case 5:
            size = voice_list[voice_number].size;
            if (size < 0x2000)
                size = 0x2000;
            if (GFS_NwFread(voice_file, 4, 0x260BA000, size) < 0)
                return;
            voice_step++;
            return;
        case 6:
            GFS_NwExecOne(voice_file);
            GFS_NwGetStat(voice_file, &status, &bytes);
            done = 0;
            if (status == 1) {
                if (bytes >= voice_list[voice_number].size) {
                    *((u32 *)(&voice_bytes_read)) = bytes;
                    GFS_NwStop(voice_file);
                    GFS_NwExecOne(voice_file);
                    voice_reading = 0;
                    voice_step++;
                    done = 1;
                } else if (bytes >= 0x2000) {
                    *((u32 *)(&voice_bytes_read)) = 0x2000;
                    voice_step++;
                    done++;
                }
            } else if (!status) {
                *((u32 *)(&voice_bytes_read)) = voice_list[voice_number].size;
                GFS_NwStop(voice_file);
                GFS_NwExecOne(voice_file);
                voice_reading = 0;
                voice_step++;
                done++;
            }
            if (!done)
                return;
        case 7:
            if ((voice_wait -= SynchConst) > 0)
                return;
            voice_pcm_setup[3] = sound_map_mix[sound_map].volume;
            voice_pcm_setup[4] = sound_map_mix[sound_map].pan;
            *((void * volatile *)(&voice_pcm)) = PCM_CreateMemHandle(voice_pcm_setup);
            PCM_NotifyWriteSize(*((void * volatile *)(&voice_pcm)), voice_list[voice_number].size);
            PCM_SetVolume(*((void * volatile *)(&voice_pcm)), 6);
            PCM_Start(*((void * volatile *)(&voice_pcm)));
            voice_step++;
        case 8:
            voice_pcm_task();
            status = PCM_GetPlayStatus(*((void * volatile *)(&voice_pcm)));
            if (status != 2 && status != 4)
                return;
            voice_playing = 1;
            voice_wait = 0;
            voice_block = 2;
            voice_starting = 0;
            voice_step = 0;
            return;
        }
    if (!voice_starting) {
        time = 0;
        if (*((void * volatile *)(&voice_pcm)))
            time = PCM_GetTime(*((void * volatile *)(&voice_pcm)));
        voice_samples_played = time;
        if (voice_file && voice_reading && voice_playing > 0) {
            bytes = (time >> 12) % 6;
            if (voice_block % 6 != bytes)
                if (*((u32 *)(&voice_bytes_read)) < voice_list[voice_number].size) {
                    size = voice_list[voice_number].sectors * 2048 - *((u32 *)(&voice_bytes_read));
                    if (size > 0x1000)
                        size = 0x1000;
                    to = (u8 *)0x260BA000 + voice_block % 6 * 0x1000;
                    size = GFS_Fread(voice_file, 2, to, size);
                    if (size >= 0) {
                        *((u32 *)(&voice_bytes_read)) += size;
                        voice_block++;
                    }
                } else {
                    GFS_NwStop(voice_file);
                    voice_reading = 0;
                }
        }
    }
    if (voice_playing > 0)
        voice_pcm_task();
    if (*((void * volatile *)(&voice_pcm))) {
        status = PCM_GetPlayStatus(*((void * volatile *)(&voice_pcm)));
        if (status != 2 && status != 4) {
            if (voice_reading) {
                if (voice_file) {
                    GFS_NwStop(voice_file);
                    GFS_NwExecOne(voice_file);
                }
                voice_reading = 0;
            }
            voice_pcm_task();
            PCM_DestroyMemHandle(*((void * volatile *)(&voice_pcm)));
            *((void * volatile *)(&voice_pcm)) = 0;
            voice_samples = (voice_left = (time = 0));
            voice_samples_played = 0;
            voice_playing = 0;
        }
    }
    if (voice_starting)
        voice_left = 60;
    else
        voice_left = (voice_samples - time) / 367;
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
