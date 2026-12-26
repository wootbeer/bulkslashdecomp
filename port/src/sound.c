/* Sound: what the game asks Sega's driver for, the voices, and the way to the loudspeakers.
 *
 * The driver itself comes from the player's disc and runs on the 68000 in m68k.c, with the sound chip in scsp.c. The
 * game leaves commands of 16 bytes for it in the sound memory. Each picture the game shows is followed by as much
 * sound as it lasts. */
#include <math.h>
#include <stdlib.h>
#include "main.h"
#include "scsp.h"
#include "room.h"

enum { SECTOR_FRAMES = 588 };

static SDL_AudioStream *out;
static u32 music_at, music_end;             /* the CD's music: sectors */
static s16 music[SECTOR_FRAMES * 2];
static int music_left;                      /* samples in it that weren't played yet */
static FILE *wav;
static u32 wav_bytes;
static int out_channels = 2, wav_channels;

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
    effects_forget();
    scsp_power(1);
    let_it_run(SCSP_RATE / 50);
    return 0;
}

u32 SND_ChgMap(u32 map)
{
    int i, wait;

    effects_forget();
    for (i = 0; i < 2; i++) {               /* twice, as Sega's does */
        if (COMMAND(0x08, (u8)map))
            return 1;
        for (wait = 0; r16u(next_command) && wait < SCSP_RATE; wait++)
            let_it_run(1);
    }
    return 0;
}

static u8 volumes[8];                       /* that the game asked for */
static int is_effect(u32 slot) { return (slot & 255) == 6 || (slot & 255) == 7; }

u32 SND_OffAllSound(void) { effects_stop(); return command(0x0D, 0, NULL); }
u32 SND_StopDsp(void) { return command(0x0C, 0, NULL); }
u32 SND_SetTlVl(u32 volume) { return COMMAND(0x82, (u8)volume); }
u32 SND_StartSeq(u32 slot, u32 bank, u32 song, u32 priority)
{
    if (is_effect(slot) && !(u8)bank)
        effect_sent((u8)slot, (u8)song, volumes[slot & 7]);
    return COMMAND(0x01, (u8)slot, (u8)bank, (u8)song, (u8)priority);
}
u32 SND_StopSeq(u32 slot) { return COMMAND(0x02, (u8)slot); }
u32 SND_PauseSeq(u32 slot) { return COMMAND(0x03, (u8)slot); }
u32 SND_ContSeq(u32 slot) { return COMMAND(0x04, (u8)slot); }
u32 SND_SetSeqVl(u32 slot, u32 volume, u32 rate)
{
    if (is_effect(slot)) {
        volumes[slot & 7] = (u8)volume;
        if (effects_are_ours())
            volume = 1;                     /* 0 is as loud as 127 for the driver */
    }
    return COMMAND(0x05, (u8)slot, (u8)volume, (u8)rate);
}
u32 SND_SetSeqPan(u32 slot, u32 by_midi, u32 pan)
{
    effect_sent_from((u8)slot, (u8)(by_midi | pan));
    return COMMAND(0x0E, (u8)slot, (u8)(by_midi | pan));
}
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

static float part_of(int volume) { return (float)(volume * volume) / 100; }

static s32 pcm_sample(u32 n) { return n < pcm.count ? r8s(pcm.ring + (pcm.first + n) % pcm.ring_size) * 256 : 0; }

/* Finer: the 8 bits leave out up to half a step. Of all that could have been there, the smoothest */
static float voice_step(int n)
{
    const s32 own = pcm_sample((u32)n);
    const float smooth = n < 2 ? (float)own : (float)(-pcm_sample((u32)n - 2) + 4 * pcm_sample((u32)n - 1) + 10 * own +
                         4 * pcm_sample((u32)n + 1) - pcm_sample((u32)n + 2)) / 16;

    return SDL_clamp(smooth, (float)own - 128, (float)own + 128);
}

/* Half way between two samples, by the 16 around it */
static float voice_between(int n)
{
    static float weights[8];
    float sum = 0;
    int i;

    if (weights[0] == 0)
        for (i = 0; i < 8; i++) {
            const float x = ((float)i + 0.5f) * SDL_PI_F;
            weights[i] = SDL_sinf(x) / x * (0.5f + 0.5f * SDL_cosf(x / 8));
            sum += 2 * weights[i];
        }
    if (sum > 0)
        for (i = 0; i < 8; i++)
            weights[i] /= sum;
    for (i = 0, sum = 0; i < 8; i++)
        sum += weights[i] * ((n >= i ? voice_step(n - i) : 0) + voice_step(n + 1 + i));
    return sum;
}

static void add_voice(float *to, int samples)
{
    const float level = pcm.volume ? ldexpf(scsp_level(), pcm.volume - 7) * part_of(settings.voice_volume) : 0;
    int i;

    for (i = 0; i < samples && pcm.state == PLAYING; i++, to += CHANNELS) {
        float s;
        if (settings.clear)
            s = pcm.half ? voice_between((int)pcm.at) : voice_step((int)pcm.at);
        else
            s = (float)(pcm.half ? (pcm_sample(pcm.at) + pcm_sample(pcm.at + 1)) / 2 : pcm_sample(pcm.at));
        if (room_around())
            to[FC] += s * level * 1.41f;
        else {
            to[FL] += s * level;
            to[FR] += s * level;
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
    SDL_AudioSpec spec = { SDL_AUDIO_S16, 2, SCSP_RATE }, has;

    if (!SDL_WasInit(SDL_INIT_AUDIO) && !SDL_InitSubSystem(SDL_INIT_AUDIO))
        return 0;
    if (SDL_GetAudioDeviceFormat(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &has, NULL))
        room_system(has.channels);
    spec.channels = out_channels = room_channels();
    out = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    return out && SDL_ResumeAudioStreamDevice(out);
}

/* Others were plugged in or pulled out, or the player chose others in the system */
void sound_devices(void)
{
    SDL_AudioSpec has;

    if (!out)
        sound_open();
    else if (SDL_GetAudioDeviceFormat(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &has, NULL))
        room_system(has.channels);          /* deliver() does the rest */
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
    head[5] = 1 | (u32)wav_channels << 16;
    head[7] = SCSP_RATE * 2 * (u32)wav_channels;
    head[8] = 0x00100000 | 2 * (u32)wav_channels;
    head[1] = wav_bytes + 36;
    head[10] = wav_bytes;
    for (i = 0; i < 11; i++)
        head[i] = SDL_Swap32LE(head[i]);
    fseek(wav, 0, SEEK_SET);
    fwrite(head, 4, 11, wav);
    fclose(wav);
    wav = NULL;
}

static void deliver(const s16 *s, int samples, int channels)
{
    enum { WANTED = SCSP_RATE / 20 };       /* 50 ms ahead */
    static const s16 silence[WANTED * CHANNELS];
    int waiting;

    if (wav && (!wav_channels || wav_channels == channels)) {
        wav_channels = channels;
        wav_bytes += (u32)fwrite(s, 2 * (size_t)channels, (size_t)samples, wav) * 2 * (u32)channels;
    }
    if (!out)
        return;
    if (channels != out_channels) {         /* the player chose others: what is left of the old ones goes */
        const SDL_AudioSpec spec = { SDL_AUDIO_S16, channels, SCSP_RATE };
        SDL_ClearAudioStream(out);
        SDL_SetAudioStreamFormat(out, &spec, NULL);
        out_channels = channels;
    }
    waiting = SDL_GetAudioStreamQueued(out) / (2 * channels);
    if (!waiting)
        SDL_PutAudioStreamData(out, silence, WANTED * 2 * channels);
    if (waiting > SCSP_RATE / 4)            /* far ahead */
        return;
    /* the two clocks are never quite the same: up to half a percent faster or slower, which can't be heard */
    SDL_SetAudioStreamFrequencyRatio(out, 1 + SDL_clamp((float)(waiting - WANTED) / WANTED, -1.0f, 1.0f) * 0.005f);
    SDL_SetAudioStreamGain(out, (float)(settings.volume * settings.volume) / 100);
    SDL_PutAudioStreamData(out, s, samples * 2 * channels);
}

/* No sample over the most there is: a little before a loud place all gets quieter, and slowly louder again.
 * night: quiet things louder, loud ones quieter */
static void finish(const float *from, s16 *to, int samples, int channels)
{
    enum { AHEAD = 128 };
    static float waiting[AHEAD][CHANNELS], level = 1, target = 1, step, loud, night = 1;
    static int at, hold;
    int i, k;

    for (i = 0; i < samples; i++) {
        float most = 0, want;
        for (k = 0; k < channels; k++)
            most = SDL_max(most, fabsf(from[k] / 32768));
        if (settings.night) {
            loud += (most - loud) * (most > loud ? 0.002f : 0.00004f);
            want = SDL_clamp(powf(SDL_max(loud, 0.004f) / 0.25f, -0.5f), 0.4f, 3.0f);
            night += (want - night) * 0.002f;
        } else
            night = 1;
        want = most * night > 0.98f ? 0.98f / (most * night) : 1;
        if (want < target) {                    /* there when that sample comes out */
            target = want;
            step = SDL_max(step, (level - target) / (AHEAD - 1));
        }
        if (want <= target + (1 - target) * 0.03f)       /* almost as loud: it must not rise before that is out either */
            hold = AHEAD + 1;
        if (hold > 0)
            hold--;
        else {
            target += (1 - target) * 0.0002f;
            step = 0;
        }
        level = level > target ? SDL_max(target, level - step) : target;
        for (k = 0; k < channels; k++) {
            *to++ = (s16)(SDL_clamp(waiting[at][k] * level, -1.0f, 1.0f) * 32767);
            waiting[at][k] = from[k] / 32768 * night;
        }
        from += CHANNELS;
        at = (at + 1) % AHEAD;
    }
}

void sound_frame(int blanks)
{
    static s16 s[1024 * CHANNELS], cd[1024 * 2];
    static float all[1024 * CHANNELS];
    static double rest;
    const int channels = room_channels();
    int samples, i;

    if (scsp_fine(settings.clear))
        effects_forget();                   /* they are made anew */
    while (blanks-- > 0) {
        rest += SCSP_RATE * 1.001 / 60;
        samples = (int)rest;
        rest -= samples;
        read_music(cd, samples);
        scsp_run(s, samples, cd);
        memset(all, 0, sizeof all);
        for (i = 0; i < samples; i++) {
            all[i * CHANNELS + FL] = (float)s[i * 2] * part_of(settings.music_volume);
            all[i * CHANNELS + FR] = (float)s[i * 2 + 1] * part_of(settings.music_volume);
        }
        memset(s, 0, sizeof s);
        movie_sound(s, samples);
        for (i = 0; i < samples; i++) {
            all[i * CHANNELS + FL] += (float)s[i * 2];
            all[i * CHANNELS + FR] += (float)s[i * 2 + 1];
        }
        add_voice(all, samples);
        effects_frame(all, samples);
        room_bass(all, samples);
        finish(all, s, samples, channels);
        deliver(s, samples, channels);
    }
}
