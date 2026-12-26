/* Sound effects without the driver's limits.
 *
 * The game has two of the driver's channels for effects: a new one cuts off the last or isn't played at all. For more
 * at once, each effect is played once on a second chip that nobody hears, and kept. Then all that the game asks for is
 * mixed here. The driver still gets the game's commands and answers them, only silently: for the game nothing changes. */
#include <math.h>
#include <stdlib.h>
#include "main.h"
#include "input.h"
#include "scsp.h"
#include "room.h"
#include "../gen/addresses.h"

enum { EFFECTS = 32, SECONDS = 8, MOST = 40, ALIKE = 4, BLOCK = 64 };
enum { SECOND_RAM = 0x05A80000, RAM_SIZE = 0x80000, SNAPSHOT_RAM = 0x05D80000 };  /* nothing of the Saturn's is there */

typedef struct {
    s16 *samples;                       /* left and right */
    int count, done;
} Sample;
static Sample effects[EFFECTS];
static int stale = 1, ready;            /* the sounds in the memory are others now; all are made */
static Chip *snapshot, *second;
static int making = -1, silent, wanted_first = -1;

typedef struct {
    int id, at, placed, age, channel;   /* channel: the driver's, 0: not one of those */
    float side;                         /* if not placed: -1 to 1 */
    float x, y, z, volume;              /* volume: the driver's, 0 to 127 */
    float heard[CHANNELS];              /* how loud each speaker plays it now */
    float sent;                         /* and how much of it the echo gets */
    Ears ears;
    int ending;
} Sound;
static Sound sounds[MOST];

/* ---- what they sound like ---- */

static void put(u32 *to, u32 number, u32 a, u32 b, u32 c, u32 d)
{
    w8u(*to + 2, a);
    w8u(*to + 3, b);
    w8u(*to + 4, c);
    w8u(*to + 5, d);
    w16u(*to, number << 8);
    *to += 16;
}

static void run_silently(int samples)
{
    s16 s[BLOCK * 2];

    for (; samples > 0; samples -= BLOCK)
        scsp_run(s, BLOCK, NULL);
}

static u32 commands_of(u32 ram) { return ram + r32u(ram + 0x404); }

/* The chip as it is now, but with nothing playing */
static void take_snapshot(void)
{
    u32 to;
    int i;

    for (i = 0; i < EFFECTS; i++) {
        free(effects[i].samples);
        memset(&effects[i], 0, sizeof effects[i]);
    }
    memset(sounds, 0, sizeof sounds);
    free(second);
    free(snapshot);
    second = scsp_copy();
    copy(SECOND_RAM, SOUND_RAM, RAM_SIZE);
    scsp_use(second, SECOND_RAM);
    run_silently(SCSP_RATE / 50);
    to = commands_of(SECOND_RAM);
    put(&to, 0x02, 0, 0, 0, 0);
    put(&to, 0x02, 6, 0, 0, 0);
    put(&to, 0x02, 7, 0, 0, 0);
    put(&to, 0x82, 15, 0, 0, 0);
    run_silently(SCSP_RATE / 2);
    snapshot = scsp_copy();
    copy(SNAPSHOT_RAM, SECOND_RAM, RAM_SIZE);
    scsp_use(NULL, 0);
    stale = ready = 0;
    making = -1;
}

static void begin(int id)
{
    u32 to;

    making = id;
    silent = 0;
    scsp_restore(second, snapshot);
    copy(SECOND_RAM, SNAPSHOT_RAM, RAM_SIZE);
    effects[id].samples = malloc(SECONDS * SCSP_RATE * 2 * sizeof(s16));
    to = commands_of(SECOND_RAM);
    put(&to, 0x05, 6, 127, 0, 0);
    put(&to, 0x01, 6, 0, (u32)id, 0);
    put(&to, 0x0E, 6, 128, 0, 0);
}

/* So many samples more of what isn't made yet */
static void make(int samples)
{
    int i;

    if (ready)
        return;
    if (making < 0) {
        for (i = 0; i < EFFECTS && effects[i].done; i++)
            ;
        if (i == EFFECTS) {
            ready = 1;
            return;
        }
        if (wanted_first >= 0 && !effects[wanted_first].done)
            i = wanted_first;
        begin(i);
    }
    scsp_use(second, SECOND_RAM);
    for (; samples > 0; samples -= BLOCK) {
        Sample *e = &effects[making];
        s16 *to = e->samples + e->count * 2;
        int loud = 0;
        scsp_run(to, BLOCK, NULL);
        for (i = 0; i < BLOCK * 2; i++)
            loud |= abs(to[i]) > 4;
        silent = loud ? 0 : silent + BLOCK;             /* so long already */
        if (e->count || loud)           /* the silence before it isn't needed */
            e->count += BLOCK;
        if (e->count >= (SECONDS - 1) * SCSP_RATE || silent > SCSP_RATE * 2 ||
            (silent > SCSP_RATE / 4 && !r8u(commands_of(SECOND_RAM) + 0x8C))) {
            e->done = 1;
            making = -1;
            break;
        }
    }
    scsp_use(NULL, 0);
}

/* ---- what is played ---- */

static int wanted(void)
{
    return settings.more_effects || settings.echo || room_around() || settings.effects_volume != settings.music_volume;
}
int effects_are_ours(void) { return ready && wanted(); }

/* Other sounds come into the memory, or all stop */
void effects_forget(void) { stale = 1; ready = 0; memset(sounds, 0, sizeof sounds); }
void effects_stop(void) { memset(sounds, 0, sizeof sounds); }

static Sound *start(int id)
{
    Sound *s = NULL;
    int i, alike = 0;

    for (i = 0; i < MOST; i++)
        if (sounds[i].volume > 0 && sounds[i].id == id && !sounds[i].ending) {
            alike++;
            if (!s || sounds[i].at > s->at)
                s = &sounds[i];
        }
    if (alike >= ALIKE)
        s->ending = 1;                  /* the oldest */
    for (s = sounds; s < sounds + MOST - 1 && s->volume > 0; s++)
        ;
    memset(s, 0, sizeof *s);
    s->id = id;
    return s;
}

static float decibels(float d) { return powf(10, d / 20); }

/* How loud and from where, as the game has it (match/main/effects.c), but from now, not from when it began */
static void hear(Sound *s, float to[CHANNELS], float *sent)
{
    float from[3] = { 0, 0, 1 };
    int i;
    float volume = s->volume, side = s->side;

    if (s->placed) {
        const float x = s->x - (float)r16s(A_ear), y = s->y - (float)r16s(A_ear + 2), z = s->z - (float)r16s(A_ear + 4);
        const float far = sqrtf(x * x + y * y + z * z);
        volume = far < 3584 ? 120 - far / 32 : 0;
        if (r16u(A_stereo))
            direction_of(s->x, s->y, s->z, from);
        side = from[0];
    }
    volume = volume > 0 ? decibels((127 - volume) * -0.375f) : 0;       /* as the driver does it: measured */
    *sent = sqrtf(volume);              /* what is far away echoes more */
    volume *= (float)(settings.effects_volume * settings.effects_volume) / 100 * scsp_level();
    *sent *= (float)(settings.effects_volume * settings.effects_volume) / 100 * scsp_level();
    for (i = 0; i < CHANNELS; i++)
        to[i] = 0;
    if (s->placed && room_around()) {
        room_speakers(from, volume, to);
        return;
    }
    if (s->placed && room_headphones())
        room_ears(&s->ears, from, volume);
    to[0] = volume * (side > 0 ? decibels(side * -24) : 1);
    to[1] = volume * (side < 0 ? decibels(side * 24) : 1);
}

/* The game asks for one; place: 0, or where */
void effect_asked(u32 id, u32 place)
{
    Sound *s;
    int i;

    wanted_first = (int)(id & 31);
    rumble_effect(id, place);
    if (!settings.more_effects || !ready || id >= EFFECTS || r16u(A_sound_map_change) || (place && r16u(A_effects_wait)))
        return;
    for (i = 0; i < MOST; i++)          /* the same twice at once is only one */
        if (sounds[i].volume > 0 && sounds[i].id == (int)id && sounds[i].age < 2 && !sounds[i].ending) {
            float was[CHANNELS], now[CHANNELS], sent, all = 0;
            int k;
            const Sound old = sounds[i];
            hear(&sounds[i], was, &sent);
            if (!place)
                sounds[i].placed = 0;
            else if (old.placed) {
                sounds[i].x = (float)(r32s(place) >> 16);
                sounds[i].y = (float)(r32s(place + 4) >> 16);
                sounds[i].z = (float)(r32s(place + 8) >> 16);
            }
            hear(&sounds[i], now, &sent);
            for (k = 0; k < CHANNELS; k++)
                all += now[k] - was[k];
            if (all < 0)
                sounds[i] = old;
            return;
        }
    s = start((int)id);
    s->volume = 120;
    s->placed = place != 0;
    if (place) {
        s->x = (float)(r32s(place) >> 16);
        s->y = (float)(r32s(place + 4) >> 16);
        s->z = (float)(r32s(place + 8) >> 16);
    }
    hear(s, s->heard, &s->sent);
}

/* The driver gets one: the only ones to be heard without `more_effects` */
void effect_sent(u32 channel, u32 id, u32 volume)
{
    Sound *s;
    int i;

    if (settings.more_effects || !effects_are_ours() || id >= EFFECTS)
        return;
    for (i = 0; i < MOST; i++)
        if (sounds[i].channel == (int)channel)
            sounds[i].ending = 1;
    s = start((int)id);
    s->channel = (int)channel;
    s->volume = volume ? (float)volume : 127;           /* as the driver has it */
    hear(s, s->heard, &s->sent);
}

/* The driver's pan for it: 0 to 127 from left to right, 128: the middle */
void effect_sent_from(u32 channel, u32 pan)
{
    int i;

    for (i = 0; i < MOST; i++)
        if (sounds[i].volume > 0 && sounds[i].channel == (int)channel && !sounds[i].ending)
            sounds[i].side = pan & 128 ? 0 : ((float)pan - 64) * 2 * 0.75f / 48;
}

/* echo: what the place gets to hear, one channel */
static void mix(float *to, float *echo, int samples)
{
    int i, k, c;

    for (i = 0; i < MOST; i++) {
        Sound *s = &sounds[i];
        const Sample *e = &effects[s->id];
        float now[CHANNELS], sent = 0, all = 0;
        const int count = SDL_min(samples, e->count - s->at);
        if (s->volume <= 0)
            continue;
        if (s->ending) {                /* it dies away in a third of a second */
            for (c = 0; c < CHANNELS; c++)
                now[c] = s->heard[c] * 0.8f;
            for (c = 0; c < 2; c++) {
                s->ears.want[c].b0 *= 0.8f;
                s->ears.want[c].b1 *= 0.8f;
            }
            sent = s->sent * 0.8f;
        } else
            hear(s, now, &sent);
        if (s->placed && room_headphones() && s->ears.begun) {
            room_ears_mix(&s->ears, e->samples, e->count, s->at, to, samples);
            for (c = 0; c < CHANNELS; c++)
                all += s->heard[c] = now[c];
        } else
            for (c = 0; c < CHANNELS; c++) {
                const s16 *from = e->samples + s->at * 2 + (c == FR || c == BR || c == SR);
                const float step = (now[c] - s->heard[c]) / (float)samples;
                float *t = to + c;
                if (s->heard[c] != 0 || now[c] != 0)
                    for (k = 0; k < count; k++, from += 2, t += CHANNELS) {
                        *t += (float)*from * s->heard[c];
                        s->heard[c] += step;
                    }
                all += s->heard[c];
            }
        if (room_echoes()) {
            const float step = (sent - s->sent) / (float)samples;
            for (k = 0; k < count; k++) {
                echo[k] += (float)(e->samples[(s->at + k) * 2] + e->samples[(s->at + k) * 2 + 1]) * 0.5f * s->sent;
                s->sent += step;
            }
        } else
            s->sent = sent;
        s->at += samples;
        s->age++;
        if ((s->ending && all < 0.01f) || s->at >= e->count)
            s->volume = 0;
    }
}

/* The driver is ready, and the first piece of its map (the effects) is marked as loaded */
static int loaded(void)
{
    const u32 v = r32u(SOUND_RAM + 0x504);

    return r32u(SOUND_RAM + 0x404) && !r8u(SOUND_RAM + 0x4E0) && v & 0x80000000 && v != 0xFFFFFFFF;
}

/* Once for each sixtieth of a second */
void effects_frame(float *to, int samples)
{
    static float echo[1024];

    if (!wanted())
        return;
    if (stale && !r16u(A_sound_map_change) && loaded())
        take_snapshot();
    if (stale)
        return;
    make(samples * 6);
    memset(echo, 0, sizeof echo);
    mix(to, echo, samples);
    room_echo(echo, to, samples);
}
