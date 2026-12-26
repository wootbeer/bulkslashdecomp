/* Sound: what the game asks Sega's driver for, the voices, and the way to the loudspeakers.
 *
 * The driver itself comes from the player's disc and runs on the 68000 in m68k.c, with the sound chip in scsp.c. The
 * game leaves commands of 16 bytes for it in the sound memory. Each picture the game shows is followed by as much
 * sound as it lasts. */
#include <math.h>
#include <stdlib.h>
#include "main.h"
#include "scsp.h"

enum { SECTOR_FRAMES = 588 };

static SDL_AudioStream *out;
static u32 music_at, music_end;             /* the CD's music: sectors */
static s16 music[SECTOR_FRAMES * 2];
static int music_left;                      /* samples in it that weren't played yet */
static FILE *wav;
static u32 wav_bytes;

/* ---- the driver ---- */

static u32 work;                            /* where the driver looks for commands */
static u32 next_command;                    /* the place the last one went to */

/* Finds a free place for a command; 0: there is none now */
static u32 free_place(void)
{
    const u32 end = work + 7 * 16;

    if (!work)
        return 0;
    if (!next_command || !r8u(next_command))
        next_command = work;
    else if (next_command < end)
        next_command += 16;
    for (; next_command < end; next_command += 16)
        if (!r8u(next_command))
            return next_command;
    return 0;
}

/* 0, or 1 if the driver has no time for it now */
static u32 command(u32 number, int count, const u8 *bytes)
{
    const u32 to = free_place();
    int i;

    if (!to)
        return 1;
    for (i = 0; i < count; i++)
        w8u(to + 2 + (u32)i, bytes[i]);
    w16u(to, number << 8);
    return 0;
}
#define COMMAND(number, ...) command(number, (int)sizeof((u8[]){ __VA_ARGS__ }), (u8[]){ __VA_ARGS__ })

/* -15 to 15, as the driver has it */
static u8 driver_pan(u32 pan) { const s32 p = (s8)pan; return (u8)(p >= 0 ? p : 16 - p); }

static void let_it_run(int samples)
{
    s16 nothing[2];

    while (samples--)
        scsp_run(nothing, 1, NULL);
}

/* init: the program, its size, the map of the sounds, its size in words */
u32 SND_Init(u32 init)
{
    u32 bytes = r16u(init + 12) * 2u;

    scsp_reset();
    zero(SOUND_RAM, 0xB000);
    copy(SOUND_RAM, r32u(init), r16u(init + 4));
    work = SOUND_RAM + r32u(SOUND_RAM + 0x404);
    bytes = (bytes + 3) & ~3u;
    copy(SOUND_RAM + r32u(SOUND_RAM + r32u(SOUND_RAM + 0x400) + 8), r32u(init + 8), bytes);
    next_command = 0;
    scsp_power(1);
    let_it_run(SCSP_RATE / 50);
    return 0;
}

u32 SND_ChgMap(u32 map)
{
    int i, wait;

    for (i = 0; i < 2; i++) {               /* twice, as Sega's does */
        if (COMMAND(0x08, (u8)map))
            return 1;
        for (wait = 0; r16u(next_command) && wait < SCSP_RATE; wait++)
            let_it_run(1);
    }
    return 0;
}

u32 SND_OffAllSound(void) { return command(0x0D, 0, NULL); }
u32 SND_StopDsp(void) { return command(0x0C, 0, NULL); }
u32 SND_SetTlVl(u32 volume) { return COMMAND(0x82, (u8)volume); }
u32 SND_StartSeq(u32 slot, u32 bank, u32 song, u32 priority) { return COMMAND(0x01, (u8)slot, (u8)bank, (u8)song, (u8)priority); }
u32 SND_StopSeq(u32 slot) { return COMMAND(0x02, (u8)slot); }
u32 SND_PauseSeq(u32 slot) { return COMMAND(0x03, (u8)slot); }
u32 SND_ContSeq(u32 slot) { return COMMAND(0x04, (u8)slot); }
u32 SND_SetSeqVl(u32 slot, u32 volume, u32 rate) { return COMMAND(0x05, (u8)slot, (u8)volume, (u8)rate); }
u32 SND_SetSeqPan(u32 slot, u32 by_midi, u32 pan) { return COMMAND(0x0E, (u8)slot, (u8)(by_midi | pan)); }
u32 SND_SetCdDaLev(u32 left, u32 right) { return COMMAND(0x80, (u8)(left << 5), (u8)(right << 5)); }
u32 SND_SetCdDaPan(u32 left, u32 right) { return COMMAND(0x81, driver_pan(left), driver_pan(right)); }

u32 SND_GetSeqStat(u32 to, u32 slot)
{
    const u32 v = work ? r16u(work + 0x80 + (slot & 255) * 2) : 0;

    w16u(to, v & 0xFF00);
    w8u(to + 2, v);
    return 0;
}

/* ---- the voices: AIFF of 8 bits, which the game reads from the CD into a ring while they play ---- */

enum { READY, PLAYING = 4, OVER };

static struct {
    int state, volume;
    u32 ring, ring_size, first, count, at;  /* first: where its samples start in the ring */
    int half;                               /* of a sample: the chip is twice as fast */
} pcm;

u32 PCM_Init(void) { return 0; }
u32 PCM_VblIn(void) { return 0; }
u32 PCM_SetErrFunc(u32 routine, u32 object) { (void)routine; (void)object; return 0; }

/* setup: work, ring, its size, sound memory, its size */
u32 PCM_CreateMemHandle(u32 setup)
{
    memset(&pcm, 0, sizeof pcm);
    pcm.ring = r32u(setup + 4);
    pcm.ring_size = r32u(setup + 8);
    pcm.volume = 7;
    return 1;
}

u32 PCM_DestroyMemHandle(u32 h) { (void)h; pcm.state = READY; return 0; }
u32 PCM_NotifyWriteSize(u32 h, u32 size) { (void)h; pcm.count = size; return 0; }
u32 PCM_SetVolume(u32 h, u32 volume) { (void)h; pcm.volume = (int)volume & 7; return 0; }

u32 PCM_Start(u32 h)
{
    u32 p = pcm.ring + 12, frames = 0;

    (void)h;
    pcm.state = OVER;
    if (memcmp(at(pcm.ring), "FORM", 4))
        return 0;
    while (p < pcm.ring + pcm.ring_size - 16) {
        if (!memcmp(at(p), "COMM", 4))
            frames = r32u(p + 10);
        if (!memcmp(at(p), "SSND", 4)) {
            pcm.first = p + 16 + r32u(p + 8) - pcm.ring;
            pcm.count = pcm.count > pcm.first ? pcm.count - pcm.first : 0;
            pcm.count = frames < pcm.count ? frames : pcm.count;
            pcm.state = PLAYING;
            return 0;
        }
        p += 8 + ((r32u(p + 4) + 1) & ~1u);
    }
    return 0;
}

u32 PCM_Stop(u32 h) { (void)h; pcm.state = OVER; return 0; }
u32 PCM_Task(u32 h) { (void)h; return 0; }
u32 PCM_GetPlayStatus(u32 h) { (void)h; return (u32)pcm.state; }
u32 PCM_GetTime(u32 h) { (void)h; return pcm.at; }

static s32 pcm_sample(u32 n) { return n < pcm.count ? r8s(pcm.ring + (pcm.first + n) % pcm.ring_size) * 256 : 0; }

static void add_voice(s16 *to, int samples)
{
    const float level = pcm.volume ? ldexpf(scsp_level(), pcm.volume - 7) : 0;
    int i, k;

    for (i = 0; i < samples && pcm.state == PLAYING; i++) {
        s32 s = pcm_sample(pcm.at);
        if (pcm.half)
            s = (s + pcm_sample(pcm.at + 1)) / 2;
        for (k = 0; k < 2; k++) {
            const s32 v = to[i * 2 + k] + (s32)((float)s * level);
            to[i * 2 + k] = (s16)SDL_clamp(v, -32768, 32767);
        }
        pcm.at += (u32)pcm.half;
        pcm.half ^= 1;
        if (pcm.at >= pcm.count)
            pcm.state = OVER;
    }
}

/* ---- the CD's music ---- */

void music_play(u32 sector, u32 count)
{
    music_at = sector;
    music_end = sector + count;
    music_left = 0;
}

void music_stop(void) { music_play(0, 0); }

static void read_music(s16 *to, int samples)
{
    int i, n;

    while (samples) {
        if (!music_left) {
            if (music_at >= music_end || !disc_read_raw(music_at, music)) {
                memset(to, 0, (size_t)samples * 4);
                return;
            }
            music_at++;
            music_left = SECTOR_FRAMES;
            for (i = 0; i < SECTOR_FRAMES * 2; i++)
                music[i] = (s16)SDL_Swap16LE((u16)music[i]);
        }
        n = SDL_min(samples, music_left);
        memcpy(to, music + (SECTOR_FRAMES - music_left) * 2, (size_t)n * 4);
        music_left -= n;
        samples -= n;
        to += n * 2;
    }
}

/* ---- */

int sound_open(void)
{
    const SDL_AudioSpec spec = { SDL_AUDIO_S16, 2, SCSP_RATE };

    if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
        return 0;
    out = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    return out && SDL_ResumeAudioStreamDevice(out);
}

/* While the game stands still */
void sound_pause(int on)
{
    if (!out)
        return;
    if (on)
        SDL_PauseAudioStreamDevice(out);
    else
        SDL_ResumeAudioStreamDevice(out);
}

/* All sound goes to a file too, for tests */
int sound_record(const char *path)
{
    wav = fopen(path, "wb");
    return wav && fseek(wav, 44, SEEK_SET) == 0;
}

void sound_close(void)
{
    u32 head[11] = { 0x46464952, 0, 0x45564157, 0x20746D66, 16, 0x00020001, SCSP_RATE, SCSP_RATE * 4, 0x00100004, 0x61746164, 0 };
    int i;

    if (out)
        SDL_DestroyAudioStream(out);
    out = NULL;
    if (!wav)
        return;
    head[1] = wav_bytes + 36;
    head[10] = wav_bytes;
    for (i = 0; i < 11; i++)
        head[i] = SDL_Swap32LE(head[i]);
    fseek(wav, 0, SEEK_SET);
    fwrite(head, 4, 11, wav);
    fclose(wav);
    wav = NULL;
}

static void deliver(const s16 *s, int samples)
{
    enum { WANTED = SCSP_RATE / 20 };       /* 50 ms ahead */
    static const s16 silence[WANTED * 2];
    int waiting;

    if (wav)
        wav_bytes += (u32)fwrite(s, 4, (size_t)samples, wav) * 4;
    if (!out)
        return;
    waiting = SDL_GetAudioStreamQueued(out) / 4;
    if (!waiting)
        SDL_PutAudioStreamData(out, silence, (int)sizeof silence);
    if (waiting > SCSP_RATE / 4)            /* far ahead */
        return;
    /* the two clocks are never quite the same: up to half a percent faster or slower, which can't be heard */
    SDL_SetAudioStreamFrequencyRatio(out, 1 + SDL_clamp((float)(waiting - WANTED) / WANTED, -1.0f, 1.0f) * 0.005f);
    SDL_SetAudioStreamGain(out, (float)(settings.volume * settings.volume) / 100);
    SDL_PutAudioStreamData(out, s, samples * 4);
}

void sound_frame(int blanks)
{
    static s16 s[1024 * 2], cd[1024 * 2];
    static double rest;
    int samples;

    while (blanks-- > 0) {
        rest += SCSP_RATE * 1.001 / 60;
        samples = (int)rest;
        rest -= samples;
        read_music(cd, samples);
        scsp_run(s, samples, cd);
        add_voice(s, samples);
        movie_sound(s, samples);
        deliver(s, samples);
    }
}
