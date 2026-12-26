/* Sound. So far only the CD's music; the driver's songs and effects and the voices are still to come, and are answered
 * so that the game goes on. */
#include "main.h"

enum { RATE = 44100, SECTOR_FRAMES = 588 };

static SDL_AudioStream *out;
static u32 music_at, music_end;             /* sectors */
static int music_level = 7;                 /* 0 to 7: 6 dB each */

/* The next part of the music, whenever the sound card needs more */
static void SDLCALL more(void *unused, SDL_AudioStream *stream, int wanted, int total)
{
    static s16 d[SECTOR_FRAMES * 2];
    int i;

    (void)unused;
    (void)total;
    for (; wanted > 0; wanted -= (int)sizeof d) {
        if (music_at < music_end && disc_read_raw(music_at, d)) {
            music_at++;
            for (i = 0; i < SECTOR_FRAMES * 2; i++)
                d[i] = music_level ? (s16)((s16)SDL_Swap16LE((u16)d[i]) >> (7 - music_level)) : 0;
        } else
            memset(d, 0, sizeof d);
        SDL_PutAudioStreamData(stream, d, (int)sizeof d);
    }
}

int sound_open(void)
{
    const SDL_AudioSpec spec = { SDL_AUDIO_S16, 2, RATE };

    if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
        return 0;
    out = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, more, NULL);
    return out && SDL_ResumeAudioStreamDevice(out);
}

void music_play(u32 sector, u32 count)
{
    SDL_LockAudioStream(out);
    music_at = sector;
    music_end = sector + count;
    SDL_UnlockAudioStream(out);
}

void music_stop(void) { music_play(0, 0); }

u32 SND_Init(u32 init) { (void)init; return 0; }
u32 SND_ChgMap(u32 map) { (void)map; return 0; }
u32 SND_OffAllSound(void) { return 0; }
u32 SND_StopDsp(void) { return 0; }
u32 SND_SetTlVl(u32 volume) { (void)volume; return 0; }
u32 SND_StartSeq(u32 channel, u32 bank, u32 song, u32 priority) { (void)channel; (void)bank; (void)song; (void)priority; return 0; }
u32 SND_StopSeq(u32 channel) { (void)channel; return 0; }
u32 SND_PauseSeq(u32 channel) { (void)channel; return 0; }
u32 SND_ContSeq(u32 channel) { (void)channel; return 0; }
u32 SND_SetSeqVl(u32 channel, u32 volume, u32 time) { (void)channel; (void)volume; (void)time; return 0; }
u32 SND_SetSeqPan(u32 channel, u32 mono, u32 pan) { (void)channel; (void)mono; (void)pan; return 0; }
u32 SND_GetSeqStat(u32 state, u32 channel) { (void)channel; w16u(state, 0); w16u(state + 2, 0); return 0; }
u32 SND_SetCdDaLev(u32 left, u32 right) { (void)right; music_level = (int)(left & 7); return 0; }
u32 SND_SetCdDaPan(u32 left, u32 right) { (void)left; (void)right; return 0; }

/* The voices: one that starts has ended at the next look */
u32 PCM_Init(void) { return 0; }
u32 PCM_VblIn(void) { return 0; }
u32 PCM_SetErrFunc(u32 routine, u32 object) { (void)routine; (void)object; return 0; }
u32 PCM_CreateMemHandle(u32 setup) { (void)setup; return 1; }
u32 PCM_DestroyMemHandle(u32 pcm) { (void)pcm; return 0; }
u32 PCM_NotifyWriteSize(u32 pcm, u32 size) { (void)pcm; (void)size; return 0; }
u32 PCM_SetVolume(u32 pcm, u32 volume) { (void)pcm; (void)volume; return 0; }
u32 PCM_Start(u32 pcm) { (void)pcm; return 0; }
u32 PCM_Stop(u32 pcm) { (void)pcm; return 0; }
u32 PCM_Task(u32 pcm) { (void)pcm; return 0; }
u32 PCM_GetPlayStatus(u32 pcm) { (void)pcm; return 5; }
u32 PCM_GetTime(u32 pcm) { (void)pcm; return 0; }
