/* Voice task more */
#include "game.h"

typedef struct { s32 f0; s32 f4; s32 f8; s32 f12; } Of_voice_list;
typedef struct { s32 f0; s32 f4; } Of_data_06021A50;
typedef struct { s32 start, sectors, size, samples; } Voice;
typedef struct { s32 volume, pan; } SoundMap;
extern s16 sound_map, voice_playing, voice_reading, voice_starting, voice_step;
extern u16 data_06023B34, voice_number;
extern s32 voice_file, voice_left, voice_samples, voice_samples_played;
extern void *volatile voice_pcm;
extern void *PCM_CreateMemHandle();
extern Voice voice_list[];
extern SoundMap data_06021A50[];
extern s32 data_06023F20[];
extern s8 data_060FFC12;
extern s16 voice_wait;
extern u32 voice_bytes_read;
extern s32 GFS_Fread(), GFS_NwCdRead(), GFS_NwExecOne(), GFS_NwFread(), GFS_NwStop(), GFS_Seek(), PCM_GetPlayStatus(), PCM_GetTime();
extern void GFS_NwGetStat(), PCM_DestroyMemHandle(), PCM_NotifyWriteSize(), PCM_SetVolume(), PCM_Start(), PCM_Stop(), voice_pcm_task();

void voice_task(void)
{
    u8 *to;
    s32 status, bytes, time, done, size;

    voice_samples_played = 0;
    if (voice_starting && voice_file)
        switch (voice_step) {
        case 0:
            if (voice_pcm)
                PCM_Stop(voice_pcm);
            GFS_NwStop(voice_file);
            GFS_NwExecOne(voice_file);
            voice_step++;
            break;
        case 1:
            if (voice_pcm)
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
            data_06023B34 = 0;
            voice_bytes_read = 0;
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
                    voice_bytes_read = bytes;
                    GFS_NwStop(voice_file);
                    GFS_NwExecOne(voice_file);
                    voice_reading = 0;
                    voice_step++;
                    done = 1;
                } else if (bytes >= 0x2000) {
                    voice_bytes_read = 0x2000;
                    voice_step++;
                    done++;
                }
            } else if (!status) {
                voice_bytes_read = voice_list[voice_number].size;
                GFS_NwStop(voice_file);
                GFS_NwExecOne(voice_file);
                voice_reading = 0;
                voice_step++;
                done++;
            }
            if (!done)
                return;
        case 7:
            if ((voice_wait -= data_060FFC12) > 0)
                return;
            data_06023F20[3] = data_06021A50[sound_map].volume;
            data_06023F20[4] = data_06021A50[sound_map].pan;
            voice_pcm = PCM_CreateMemHandle(data_06023F20);
            PCM_NotifyWriteSize(voice_pcm, voice_list[voice_number].size);
            PCM_SetVolume(voice_pcm, 6);
            PCM_Start(voice_pcm);
            voice_step++;
        case 8:
            voice_pcm_task();
            status = PCM_GetPlayStatus(voice_pcm);
            if (status != 2 && status != 4)
                return;
            voice_playing = 1;
            voice_wait = 0;
            data_06023B34 = 2;
            voice_starting = 0;
            voice_step = 0;
            return;
        }
    if (!voice_starting) {
        time = 0;
        if (voice_pcm)
            time = PCM_GetTime(voice_pcm);
        voice_samples_played = time;
        if (voice_file && voice_reading && voice_playing > 0) {
            bytes = (time >> 12) % 6;
            if (data_06023B34 % 6 != bytes)
                if (voice_bytes_read < voice_list[voice_number].size) {
                    size = voice_list[voice_number].sectors * 2048 - voice_bytes_read;
                    if (size > 0x1000)
                        size = 0x1000;
                    to = (u8 *)0x260BA000 + data_06023B34 % 6 * 0x1000;
                    size = GFS_Fread(voice_file, 2, to, size);
                    if (size >= 0) {
                        voice_bytes_read += size;
                        data_06023B34++;
                    }
                } else {
                    GFS_NwStop(voice_file);
                    voice_reading = 0;
                }
        }
    }
    if (voice_playing > 0)
        voice_pcm_task();
    if (voice_pcm) {
        status = PCM_GetPlayStatus(voice_pcm);
        if (status != 2 && status != 4) {
            if (voice_reading) {
                if (voice_file) {
                    GFS_NwStop(voice_file);
                    GFS_NwExecOne(voice_file);
                }
                voice_reading = 0;
            }
            voice_pcm_task();
            PCM_DestroyMemHandle(voice_pcm);
            voice_pcm = 0;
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
