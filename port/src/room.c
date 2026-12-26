/* Where a sound comes from: loudspeakers around the player, or headphones that pretend to be them; the echo of the
 * place a stage plays in; deep bass. Only the effects
 * come from all around and echo; music stays in front, the voices in the middle. */
#include <math.h>
#include <stdlib.h>
#include "main.h"
#include "scsp.h"
#include "room.h"
#include "../gen/addresses.h"

#define PI 3.14159265f
enum { STEREO, SYSTEM, HEADPHONES, FIVE_1, SEVEN_1 };

static int system_channels = 2;

void room_system(int channels) { system_channels = channels; }

static int layout(void)
{
    if (settings.speakers == SYSTEM)
        return system_channels >= 8 ? SEVEN_1 : system_channels >= 6 ? FIVE_1 : STEREO;
    return settings.speakers;
}

int room_channels(void) { return layout() == SEVEN_1 ? 8 : layout() == FIVE_1 ? 6 : 2; }
int room_around(void) { return room_channels() > 2; }
int room_headphones(void) { return layout() == HEADPHONES; }

/* How loud each speaker plays what comes from there, together as loud as `volume` in front.
 * to: right, up, forward; shorter than 1 if it is near: then it comes from everywhere */
void room_speakers(const float from[3], float volume, float to[CHANNELS])
{
    static const struct { int channel; float at; } five[] = { { FL, -30 }, { FR, 30 }, { BR, 110 }, { BL, 250 }, { FL, 330 } },
        seven[] = { { FL, -30 }, { FR, 30 }, { SR, 90 }, { BR, 150 }, { BL, 210 }, { SL, 270 }, { FL, 330 } };
    const int many = layout() == SEVEN_1, count = many ? 6 : 4;
    float angle = atan2f(from[0], from[2]) * 180 / PI, part, near = 1 - SDL_min(hypotf(from[0], from[2]), 1.0f);
    int i;

    volume *= 1.2f;
    if (angle < -30)
        angle += 360;
    for (i = 0; i < CHANNELS; i++)
        to[i] = 0;
    for (i = 0; i < count - 1; i++)
        if (angle < (many ? seven : five)[i + 1].at)
            break;
    part = (angle - (many ? seven : five)[i].at) / ((many ? seven : five)[i + 1].at - (many ? seven : five)[i].at);
    part = SDL_clamp(part, 0.0f, 1.0f) * PI / 2;
    to[(many ? seven : five)[i].channel] = cosf(part);
    to[(many ? seven : five)[i + 1].channel] = sinf(part);
    for (i = 0; i < count; i++) {
        float *t = &to[(many ? seven : five)[i].channel];
        *t = sqrtf(*t * *t * (1 - near) + near / (float)count) * volume;
    }
}

/* ---- headphones: the farther ear hears it later and duller (after Brown and Duda), and what is behind is duller too ---- */

void room_ears(Ears *e, const float from[3], float volume)
{
    const float t = 7840.0f / SCSP_RATE, side = SDL_clamp(from[0], -1.0f, 1.0f), angle = asinf(side);
    const float behind = from[2] < 0 ? -from[2] : 0;
    int i;

    volume *= 1.2f;
    for (i = 0; i < 2; i++) {
        const float to_ear = acosf(i ? side : -side);                       /* 0: straight into it */
        const float high = 1.05f + 0.95f * cosf(SDL_min(to_ear / (150 * PI / 180), 1.0f) * PI);
        e->want[i].later = (i ? -1 : 1) * side > 0 ? 0.0875f / 343 * (fabsf(angle) + fabsf(side)) * SCSP_RATE : 0;
        e->want[i].b0 = (2 * high + t) / (2 + t) * volume;
        e->want[i].b1 = (t - 2 * high) / (2 + t) * volume;
        e->want[i].dull = behind * 0.45f;
    }
    if (!e->begun)
        memcpy(e->is, e->want, sizeof e->is);
    e->begun = 1;
}

static float between(const s16 *s, int count, float at)
{
    const int i = (int)floorf(at);
    const float f = at - (float)i, a = i >= 0 && i < count ? (float)(s[i * 2] + s[i * 2 + 1]) / 2 : 0;
    const float b = i + 1 >= 0 && i + 1 < count ? (float)(s[i * 2 + 2] + s[i * 2 + 3]) / 2 : 0;

    return a + (b - a) * f;
}

void room_ears_mix(Ears *e, const s16 *samples, int count, int at, float *to, int n)
{
    const float t = 7840.0f / SCSP_RATE, a1 = (t - 2) / (2 + t);
    int i, k;

    for (k = 0; k < 2; k++) {
        Ear *is = &e->is[k];
        const Ear *want = &e->want[k];
        const float later = (want->later - is->later) / (float)n, b0 = (want->b0 - is->b0) / (float)n;
        const float b1 = (want->b1 - is->b1) / (float)n, dull = (want->dull - is->dull) / (float)n;
        for (i = 0; i < n; i++) {
            const float x = between(samples, count, (float)(at + i) - is->later);
            const float y = is->b0 * x + is->b1 * e->x[k] - a1 * e->y[k];
            e->x[k] = x;
            e->y[k] = y;
            e->low[k] += (y - e->low[k]) * 0.4f;
            to[i * CHANNELS + k] += y + (e->low[k] - y) * is->dull;
            is->later += later;
            is->b0 += b0;
            is->b1 += b1;
            is->dull += dull;
        }
    }
}

/* ---- echo ---- */

enum { LINES = 8, LINE = 8192, FAR = 32768 };
typedef struct {
    float size, seconds, bright, hall;      /* a hall: how large, how long it sounds, how bright, how loud */
    float later, far, again;                /* a wall far away: after so many seconds, how loud, how much of it comes back again */
    int street;                             /* less of it above the roofs */
} Place;
static const Place places[7] = {
    { 0.7f, 0.9f, 0.35f, 0.12f, 0.23f, 0.30f, 0.30f, 1 },   /* the city by the sea */
    { 0.8f, 1.3f, 0.45f, 0.14f, 0.19f, 0.26f, 0.35f, 1 },   /* the night city */
    { 1.0f, 1.2f, 0.30f, 0.08f, 0.45f, 0.28f, 0.30f, 0 },   /* the dry land */
    { 1.0f, 1.0f, 0.30f, 0.00f, 0.30f, 0.00f, 0.00f, 0 },   /* space */
    { 0.6f, 1.6f, 0.60f, 0.18f, 0.11f, 0.16f, 0.40f, 0 },   /* the tunnels */
    { 0.7f, 0.6f, 0.18f, 0.12f, 0.26f, 0.18f, 0.20f, 1 },   /* snow */
    { 1.3f, 2.6f, 0.45f, 0.20f, 0.17f, 0.16f, 0.35f, 0 },   /* the fortress */
};
static float line[LINES][LINE], low[LINES], wall[2][FAR], wall_low[2];
static u32 now_at;
static int stage_of_echo = -1;

int room_echoes(void) { return settings.echo && stage_number >= 0 && stage_number < 7 && stage_number != 3; }

/* from: what sounds in it, one channel */
void room_echo(const float *from, float *to, int n)
{
    static const int longs[LINES] = { 1031, 1327, 1523, 1871, 2053, 2311, 2647, 2963 };
    static const int near_first[LINES] = { FL, FR, FR, FL, FL, FR, FR, FL }, around[LINES] = { FL, FR, BL, BR, SL, SR, BR, BL };
    const Place *p;
    float back[LINES], loud, street = 1;
    int delay[LINES], i, k, later;

    if (!room_echoes()) {
        stage_of_echo = -1;
        return;
    }
    p = &places[stage_number];
    if (stage_of_echo != stage_number) {
        memset(line, 0, sizeof line);
        memset(wall, 0, sizeof wall);
        memset(low, 0, sizeof low);
        memset(wall_low, 0, sizeof wall_low);
        stage_of_echo = stage_number;
    }
    if (p->street)
        street = SDL_clamp(1 + (float)r16s(A_ear + 2) / 1500, 0.3f, 1.0f);      /* up is less */
    loud = (settings.echo > 1 ? 1.7f : 1) * street;
    for (k = 0; k < LINES; k++) {
        delay[k] = (int)((float)longs[k] * p->size);
        back[k] = powf(10, -3 * (float)delay[k] / SCSP_RATE / p->seconds);
    }
    later = (int)(p->later * SCSP_RATE);
    for (i = 0; i < n; i++, now_at++) {
        float out[LINES], sum = 0, w[2];
        float *t = to + i * CHANNELS;
        for (k = 0; k < LINES; k++) {
            low[k] += (line[k][(now_at - (u32)delay[k]) & (LINE - 1)] - low[k]) * (0.2f + 0.8f * p->bright);
            out[k] = low[k] * back[k];
            sum += out[k];
        }
        for (k = 0; k < LINES; k++) {
            const int c = room_around() ? room_channels() == 6 && around[k] >= SL ? around[k] - 2 : around[k] : near_first[k];
            line[k][now_at & (LINE - 1)] = out[k] - sum * (2.0f / LINES) + (k & 1 ? -from[i] : from[i]) + 1e-20f;
            t[c] += out[k] * p->hall * loud;
        }
        for (k = 0; k < 2; k++) {           /* from side to side */
            wall_low[k] += (wall[k][(now_at - (u32)(later + k * later / 3)) & (FAR - 1)] - wall_low[k]) * (0.1f + 0.5f * p->bright);
            w[k] = wall_low[k];
        }
        for (k = 0; k < 2; k++) {
            wall[k][now_at & (FAR - 1)] = from[i] + w[1 - k] * p->again;
            t[(room_around() ? BL : FL) + k] += w[k] * p->far * loud * 0.6f;
            t[FL + k] += w[k] * p->far * loud * 0.4f;
        }
    }
}

/* ---- bass ---- */

/* What is under 90 Hz louder; with a bass speaker it goes there too */
void room_bass(float *bus, int n)
{
    static float once[CHANNELS], twice[CHANNELS];
    static const float more[3] = { 0, 0.8f, 1.8f };
    const float step = 1 - expf(-2 * PI * 90 / SCSP_RATE), by = more[settings.bass];
    int i, k;

    if (!settings.bass)
        return;
    for (i = 0; i < n; i++, bus += CHANNELS) {
        float deep = 0;
        for (k = 0; k < CHANNELS; k++) {
            if (k == LFE)
                continue;
            once[k] += (bus[k] - once[k]) * step + 1e-20f;
            twice[k] += (once[k] - twice[k]) * step;
            deep += twice[k];
            if (!room_around())
                bus[k] += twice[k] * by;
        }
        if (room_around())
            bus[LFE] += deep * by * 0.5f;
    }
}
