/* The Saturn's sound chip (SCSP): 32 voices that play samples or modulate each other, an effect processor, timers.
 * Written from what is known of the hardware; envelopes and tables follow Yamaha's figures. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "m68k.h"
#include "scsp.h"

enum { VOICES = 32, CYCLES = 256 /* of the 68000 for each sample: 11.2896 MHz */ };
enum { ATTACK, DECAY_1, DECAY_2, RELEASE };
enum { INT_DMA = 1 << 4, INT_CPU = 1 << 5, INT_TIMER = 1 << 6, INT_SAMPLE = 1 << 10 };

typedef struct {
    int on, stage, backwards, released;
    u32 place;                      /* samples from the start, 20.12 */
    float level;                    /* attenuation: 0 to 1023, 3/32 dB each */
    u32 wave;                       /* of the slow oscillator, 0 to 1 in 32 bits */
    u32 wave_noise;
} Voice;

/* All that the chip and its processor know. There can be a second one, with its own memory */
struct Chip {
    M68k cpu;
    int cpu_on;
    u16 regs[0xF00 / 2];
    Voice voices[VOICES];
    s16 stack[64];                  /* the last outputs of the voices, for modulation */
    u32 stack_at;
    u32 timers[3];                  /* 8.8 */
    u32 noise;
    struct {                        /* the effect processor */
        s32 temp[128], mems[32], mixs[16];
        s16 efreg[16], exts[2];
        u32 dec;
        int steps;                  /* the last one that does something */
    } dsp;
};
static Chip first = { .noise = 1 }, *chip = &first;
static u32 ram = SOUND_RAM;
static int fine;
static float gain[1024];            /* by attenuation */

#define REG(a) chip->regs[(a) >> 1]
#define VOICE(n, a) chip->regs[(n) * 16 + ((a) >> 1)]

static s32 ram16(u32 a) { return r16s(ram + (a & 0x7FFFE)); }
static s32 ram8(u32 a) { return r8s(ram + (a & 0x7FFFF)); }
static s32 clamp(s32 v, s32 most) { return v > most ? most : v < -most - 1 ? -most - 1 : v; }

/* ---- the effect processor ---- */

/* 24 bits in 16: a sign, 4 bits for how large, 11 of the number */
static u32 pack(s32 v)
{
    const u32 sign = (u32)v >> 23 & 1;
    u32 t = ((u32)v ^ (u32)v << 1) & 0xFFFFFF, e = 0;

    while (e < 12 && !(t & 0x800000)) {
        t <<= 1;
        e++;
    }
    v = e < 12 ? (s32)((u32)v << e & 0x3FFFFF) : (s32)((u32)v << 11);
    return sign << 15 | e << 11 | ((u32)v >> 11 & 0x7FF);
}

static s32 unpack(u32 v)
{
    const u32 sign = v >> 15 & 1;
    u32 e = v >> 11 & 15, r = (v & 0x7FF) << 11;

    if (e > 11) {
        e = 11;
        r |= sign << 22;
    } else
        r |= (sign ^ 1) << 22;
    r |= sign << 23;
    return (s32)(r << 8) >> 8 >> e;
}

static void dsp_find_end(void)
{
    int i;

    for (i = 128; i > 0; i--)
        if (REG(0x7F8 + i * 8) | REG(0x7FA + i * 8) | REG(0x7FC + i * 8) | REG(0x7FE + i * 8))
            break;
    chip->dsp.steps = i;
}

static void dsp_run(void)
{
    const u32 ring = 0x2000u << (REG(0x402) >> 7 & 3), base = (u32)(REG(0x402) & 0x7F) << 12;      /* words */
    s32 acc = 0, shifted = 0, x, y, b, input = 0, read = 0, fraction = 0, y_reg = 0;
    u32 address_reg = 0;
    int i;

    for (i = 0; i < 16; i++)
        chip->dsp.efreg[i] = 0;
    for (i = 0; i < chip->dsp.steps; i++) {
        const u32 w0 = REG(0x800 + i * 8), w1 = REG(0x802 + i * 8), w2 = REG(0x804 + i * 8), w3 = REG(0x806 + i * 8);
        const u32 from = w1 >> 6 & 63, shift = w2 >> 4 & 3;

        if (from < 32)
            input = chip->dsp.mems[from];
        else if (from < 48)
            input = chip->dsp.mixs[from - 32] * 16;
        else if (from < 50)
            input = chip->dsp.exts[from - 48] * 256;
        else
            input = 0;
        if (w1 & 0x20) {
            chip->dsp.mems[w1 & 31] = read;
            if (from == (w1 & 31))
                input = read;
        }
        b = 0;
        if (!(w2 & 2)) {
            b = w2 & 1 ? acc : chip->dsp.temp[((w0 >> 8) + chip->dsp.dec) & 127];
            if (w2 & 4)
                b = -b;
        }
        x = w1 & 0x8000 ? input : chip->dsp.temp[((w0 >> 8) + chip->dsp.dec) & 127];
        switch (w1 >> 13 & 3) {
        case 0: y = fraction; break;
        case 1: y = (s16)REG(0x700 + (w3 >> 9 & 63) * 2) >> 3; break;
        case 2: y = y_reg >> 11 & 0x1FFF; break;
        default: y = y_reg >> 4 & 0x0FFF;
        }
        if (w2 & 8)
            y_reg = input;
        shifted = shift == 0 || shift == 3 ? acc : acc * 2;
        if (shift < 2)
            shifted = clamp(shifted, 0x7FFFFF);
        else
            shifted = (s32)((u32)shifted << 8) >> 8;
        y = (s32)((u32)y << 19) >> 19;
        acc = (s32)((s64)x * y >> 12) + b;
        if (w0 & 0x80)
            chip->dsp.temp[(w0 + chip->dsp.dec) & 127] = shifted;
        if (w2 & 0x40)
            fraction = shift == 3 ? shifted & 0xFFF : shifted >> 11 & 0x1FFF;
        if (w2 & 0x6000 && i & 1) {
            u32 a = REG(0x780 + (w3 >> 2 & 31) * 2);
            if (!(w2 & 0x8000))
                a += chip->dsp.dec;
            if (w3 & 2)
                a += address_reg & 0xFFF;
            if (w3 & 1)
                a++;
            a &= w2 & 0x8000 ? 0xFFFF : ring - 1;
            a = ram + ((a + base) * 2 & 0x7FFFE);
            if (w2 & 0x2000)
                read = w3 & 0x8000 ? r16s(a) * 256 : unpack(r16u(a));
            if (w2 & 0x4000)
                w16u(a, w3 & 0x8000 ? (u32)(shifted >> 8) : pack(shifted));
        }
        if (w2 & 0x80)
            address_reg = shift == 3 ? (u32)shifted >> 12 & 0xFFF : (u32)input >> 16 & 0xFFF;
        if (w2 & 0x1000)
            chip->dsp.efreg[w2 >> 8 & 15] = (s16)clamp(chip->dsp.efreg[w2 >> 8 & 15] + (shifted >> 8), 32767);
    }
    chip->dsp.dec--;
    memset(chip->dsp.mixs, 0, sizeof chip->dsp.mixs);
}

/* ---- the voices ---- */

/* How fast a stage of the envelope goes: the rate with the pitch taken in, 0 to 63 */
static int speed(int n, int rate)
{
    const int scaling = VOICE(n, 0x0A) >> 10 & 15, pitch = VOICE(n, 0x10);
    int r = rate * 2;

    if (scaling < 15)
        r += (scaling + (((pitch >> 11 & 15) ^ 8) - 8)) * 2 + (pitch >> 9 & 1);
    return rate == 0 || r < 0 ? 0 : r > 63 ? 63 : r;
}

/* What is added each sample, for a speed */
static float step_of(int r) { return r < 2 ? 0 : ldexpf((float)(4 + (r & 3)) / 4, r / 4 - 13); }

static void envelope(int n)
{
    Voice *v = &chip->voices[n];
    const u32 a = VOICE(n, 8), b = VOICE(n, 0x0A);
    int r;

    switch (v->stage) {
    case ATTACK:
        r = speed(n, a & 31);
        if (r >= 62)
            v->level = 0;
        else
            v->level -= (v->level + 1) * step_of(r) / 16;
        if (v->level <= 0) {
            v->level = 0;
            if (!(b & 0x4000))
                v->stage = DECAY_1;
        }
        break;
    case DECAY_1:
        v->level += step_of(speed(n, a >> 6 & 31));
        if ((int)v->level >> 5 >= (int)(b >> 5 & 31))
            v->stage = DECAY_2;
        break;
    case DECAY_2:
        v->level += step_of(speed(n, a >> 11));
        break;
    case RELEASE:
        v->level += step_of(speed(n, b & 31));
        if (v->level >= 960)
            v->on = 0;
    }
    if (v->level > 1023)
        v->level = 1023;
}

static void start_voice(int n)
{
    Voice *v = &chip->voices[n];

    v->on = 1;
    v->stage = ATTACK;
    v->place = 0;
    v->backwards = 0;
    v->level = 640;
    if (speed(n, VOICE(n, 8) & 31) >= 62)
        v->level = 0;
    if (VOICE(n, 0x12) & 0x8000)
        v->wave = 0;
}

/* All voices whose key is down start, the others are let go */
static void keys(void)
{
    int n;

    for (n = 0; n < VOICES; n++) {
        const int down = VOICE(n, 0) >> 11 & 1;
        if (down && (!chip->voices[n].on || chip->voices[n].stage == RELEASE))
            start_voice(n);
        else if (!down && chip->voices[n].on)
            chip->voices[n].stage = RELEASE;
        VOICE(n, 0) &= 0xEFFF;
    }
}

/* A wave of the slow oscillator: -1 to 1 */
static float slow_wave(const Voice *v, u32 shape)
{
    const float t = (float)v->wave / 4294967296.0f;

    switch (shape) {
    case 0: return t < 0.5f ? t * 2 : t * 2 - 2;                                /* saw */
    case 1: return t < 0.5f ? 1 : -1;
    case 2: return t < 0.25f ? t * 4 : t < 0.75f ? 2 - t * 4 : t * 4 - 4;       /* triangle */
    }
    return (float)(s32)v->wave_noise / 2147483648.0f;
}

static s32 sample_of(int n, u32 at)
{
    const u32 start = (u32)(VOICE(n, 0) & 15) << 16 | VOICE(n, 2);

    return VOICE(n, 0) & 0x10 ? ram8(start + at) * 256 : ram16((start & ~1u) + at * 2);
}

int scsp_fine(int on)
{
    const int was = fine;

    fine = on;
    return was != on;
}

/* Between two samples, by a curve through four */
static s32 curve(int n, u32 at, s32 b, s32 c)
{
    const u32 i = at >> 12 & 0xFFFFF, from = VOICE(n, 4), to = VOICE(n, 6);
    const float f = (float)(at & 0xFFF) / 4096, a = (float)(i ? sample_of(n, i - 1) : b);
    const float d = (float)sample_of(n, (VOICE(n, 0) >> 5 & 3) == 1 && to > from + 2 && i + 2 >= to ? i + 2 - (to - from) : i + 2);
    const float x = (float)b, y = (float)c;

    return clamp((s32)(x + 0.5f * f * (y - a + f * (2 * a - 5 * x + 4 * y - d + f * (3 * (x - y) + d - a)))), 32767);
}

/* The voice's place in its sample goes on, and turns or ends at the loop's end */
static void go_on(int n, u32 by)
{
    Voice *v = &chip->voices[n];
    const u32 from = (u32)VOICE(n, 4) << 12, to = (u32)VOICE(n, 6) << 12, how = VOICE(n, 0) >> 5 & 3;
    const u32 was = v->place;

    if (v->backwards)
        v->place = was > by ? was - by : 0;
    else
        v->place = was + by;
    if (v->stage == ATTACK && VOICE(n, 0x0A) & 0x4000 && v->place >= from)
        v->stage = DECAY_1;
    if (to <= from && how) {
        if (v->place >= to)
            v->place = from;
        return;
    }
    switch (how) {
    case 0:
        if (v->place >= to) {
            v->on = 0;
            v->level = 1023;
        }
        break;
    case 1:
        while (v->place >= to)
            v->place -= to - from;
        break;
    case 2:
        if (!v->backwards && v->place >= from) {
            v->backwards = 1;
            v->place = to - (v->place - from) % (to - from);
        } else if (v->backwards && v->place < from)
            v->place += to - from;
        break;
    default:
        if (!v->backwards && v->place >= to) {
            v->backwards = 1;
            v->place = to - (v->place - to) % (to - from);
        } else if (v->backwards && v->place < from) {
            v->backwards = 0;
            v->place = from + (from - v->place) % (to - from);
        }
    }
}

static s32 voice(int n)
{
    static const float slow_hz[32] = { .17f, .19f, .23f, .27f, .34f, .39f, .45f, .55f, .68f, .78f, .92f, 1.1f, 1.39f,
        1.6f, 1.87f, 2.27f, 2.87f, 3.31f, 3.92f, 4.79f, 6.15f, 7.18f, 8.6f, 10.8f, 14.4f, 17.2f, 21.5f, 28.7f, 43.1f,
        57.4f, 86.1f, 172.3f };
    static const float cents[8] = { 0, 7, 13.5f, 27, 55, 112, 230, 494 }, loudness[8] = { 0, .4f, .8f, 1.5f, 3, 6, 12, 24 };
    Voice *v = &chip->voices[n];
    const u32 source = VOICE(n, 0) >> 7 & 3, pitch = VOICE(n, 0x10), slow = VOICE(n, 0x12);
    const int octave = ((int)(pitch >> 11 & 15) ^ 8) - 8;
    const u32 modulation = VOICE(n, 0x0E) >> 12;
    float by = (float)(1024 + (pitch & 1023)) * 4, level;
    s32 s = 0;

    if (slow >> 5 & 7)
        by *= exp2f(slow_wave(v, slow >> 8 & 3) * cents[slow >> 5 & 7] / 1200);
    by = ldexpf(by, octave);

    if (source == 0) {
        u32 at = v->place;
        s32 a, b;
        if (modulation >= 5) {
            const s32 m = chip->stack[(chip->stack_at + (VOICE(n, 0x0E) >> 6 & 63)) & 63] + chip->stack[(chip->stack_at + (VOICE(n, 0x0E) & 63)) & 63];
            at += (u32)(m / 2 * 4096 >> (16 - modulation));
        }
        a = sample_of(n, at >> 12 & 0xFFFFF);
        b = sample_of(n, (at >> 12 & 0xFFFFF) + 1);
        s = fine ? curve(n, at, a, b) : a + ((b - a) * (s32)(at & 0xFFF) >> 12);
    } else if (source == 1)
        s = (s16)chip->noise;
    if (VOICE(n, 0) & 0x200)
        s ^= 0x7FFF;
    if (VOICE(n, 0) & 0x400)
        s = (s16)(s ^ 0x8000);

    if (!(VOICE(n, 0x0C) & 0x100)) {                    /* not as it is */
        level = v->stage == ATTACK && VOICE(n, 8) & 0x20 ? 0 : v->level;
        level += (float)((VOICE(n, 0x0C) & 255) * 4);
        if (slow & 7)
            level += (slow_wave(v, slow >> 3 & 3) + 1) / 2 * loudness[slow & 7] * (32 / 3.0f);
        s = level >= 1023 ? 0 : (s32)((float)s * gain[(int)level]);
    }

    v->wave += (u32)(slow_hz[slow >> 10 & 31] * (4294967296.0f / SCSP_RATE));
    if (v->wave < (u32)(slow_hz[slow >> 10 & 31] * (4294967296.0f / SCSP_RATE)))
        v->wave_noise = chip->noise * 2654435761u;
    envelope(n);
    go_on(n, (u32)by);
    return s;
}

static float send(u32 level) { return level ? ldexpf(1, (int)level - 7) : 0; }

/* to both sides: pan is 0 to 15 (each 3 dB less) for the left one, from 16 on for the right one */
static void put_out(float *left, float *right, s32 s, u32 how)
{
    const float l = (float)s * send(how >> 5 & 7), less = (how & 15) == 15 ? 0 : gain[(how & 15) * 32];

    *left += how & 16 ? l : l * less;
    *right += how & 16 ? l * less : l;
}

/* ---- registers, timers, interrupts ---- */

int m68k_interrupt(void)
{
    const u32 asked = REG(0x41E) & REG(0x420);
    int level = 0, i;

    for (i = 0; asked && i <= 10; i++)
        if (asked >> i & 1) {
            const int b = i > 7 ? 7 : i;
            const int l = (REG(0x424) >> b & 1) | (REG(0x426) >> b & 1) << 1 | (REG(0x428) >> b & 1) << 2;
            level = l > level ? l : level;
        }
    return level;
}

static void timer_step(int i)
{
    const u32 how = REG(0x418 + i * 2) >> 8 & 7;

    chip->timers[i] += 256u >> how;
    if (chip->timers[i] >= 0x10000) {
        chip->timers[i] = 0;
        REG(0x420) |= (u16)(INT_TIMER << i);
    }
}

static void write16(u32 a, u32 v);

static void own_copy(void)
{
    u32 m = (u32)(REG(0x414) >> 12) << 16 | (REG(0x412) & 0xFFFE), r = REG(0x414) & 0xFFE, n = REG(0x416) & 0xFFE;

    for (; n; n -= 2, m += 2, r += 2)
        if (REG(0x416) & 0x2000)
            w16u(ram + (m & 0x7FFFE), REG(0x416) & 0x4000 || r >= 0xF00 ? 0 : REG(r));
        else if (r < 0xF00)
            write16(r, REG(0x416) & 0x4000 ? 0 : r16u(ram + (m & 0x7FFFE)));
    REG(0x416) &= 0xEFFF;
    REG(0x420) |= INT_DMA;
}

static void write16(u32 a, u32 v)
{
    if (a >= 0xF00)
        return;
    switch (a) {
    case 0x408: REG(a) = (u16)(v & 0xF800); return;     /* the rest is only read */
    case 0x418: case 0x41A: case 0x41C:
        REG(a) = (u16)v;
        chip->timers[(a - 0x418) / 2] = (v & 255) << 8;
        return;
    case 0x420: REG(a) |= v & INT_CPU; return;
    case 0x422: REG(0x420) &= (u16)~v; return;
    case 0x416:
        REG(a) = (u16)v;
        if (v & 0x1000)
            own_copy();
        return;
    }
    REG(a) = (u16)v;
    if (a < 0x400 && (a & 31) == 0 && v & 0x1000)
        keys();
    else if (a >= 0x800 && a < 0xC00)
        dsp_find_end();
}

static u32 read16(u32 a)
{
    if (a >= 0xF00)
        return 0;
    if (a == 0x404)
        return 0x0900;                                  /* MIDI: both ways empty */
    if (a == 0x408) {
        const Voice *v = &chip->voices[REG(a) >> 11];
        return (v->place >> 24 & 15) << 7 | (u32)v->stage << 5 | (u32)v->level >> 5;
    }
    if (a >= 0xEC0 && a < 0xEE0)
        return (u16)chip->dsp.efreg[(a - 0xEC0) / 2];
    return REG(a);
}

u32 m68k_read16(u32 a) { return a < 0x100000 ? r16u(ram + (a & 0x7FFFE)) : read16(a & 0xFFE); }

u32 m68k_read8(u32 a)
{
    return a < 0x100000 ? r8u(ram + (a & 0x7FFFF)) : read16(a & 0xFFE) >> (a & 1 ? 0 : 8) & 255;
}

void m68k_write16(u32 a, u32 v)
{
    if (a < 0x100000)
        w16u(ram + (a & 0x7FFFE), v);
    else
        write16(a & 0xFFE, v);
}

void m68k_write8(u32 a, u32 v)
{
    if (a < 0x100000)
        w8u(ram + (a & 0x7FFFF), v);
    else if ((a & 0xFFE) < 0xF00) {
        const u32 r = a & 0xFFE, was = r == 0x420 || r == 0x422 ? 0 : REG(r);
        write16(r, a & 1 ? (was & 0xFF00) | v : (was & 0xFF) | v << 8);
    }
}

/* ---- */

void scsp_reset(void)
{
    int i;

    memset(chip->regs, 0, sizeof chip->regs);
    memset(chip->voices, 0, sizeof chip->voices);
    memset(chip->stack, 0, sizeof chip->stack);
    memset(&chip->dsp, 0, sizeof chip->dsp);
    for (i = 0; i < 1024; i++)
        gain[i] = powf(10, (float)i * -3 / 32 / 20);
    for (i = 0; i < VOICES; i++)
        chip->voices[i].level = 1023;
    chip->cpu_on = 0;
}

void scsp_power(int on)
{
    if (on)
        m68k_reset(&chip->cpu);
    chip->cpu_on = on;
}

float scsp_level(void)
{
    const int less = 15 - (REG(0x400) & 15);            /* 3 dB each */

    return less == 15 ? 0 : ldexpf(less & 1 ? 0.7079f : 1, -(less / 2));
}

int scsp_playing(void)
{
    int n, count = 0;

    for (n = 0; n < VOICES; n++)
        count += chip->voices[n].on;
    return count;
}

void scsp_run(s16 *out, int samples, const s16 *cd)
{
    int i, n;

    for (i = 0; i < samples; i++) {
        float left = 0, right = 0, all;
        for (n = 0; n < 3; n++)
            timer_step(n);
        REG(0x420) |= INT_SAMPLE;
        if (chip->cpu_on)
            m68k_run(&chip->cpu, CYCLES);
        chip->noise = chip->noise >> 1 ^ (chip->noise & 1 ? 0x80200003u : 0);
        for (n = 0; n < VOICES; n++) {
            const s32 s = chip->voices[n].on ? voice(n) : 0;
            const u32 mix = VOICE(n, 0x14);
            if (!(VOICE(n, 0x0C) & 0x200))
                chip->stack[chip->stack_at] = (s16)clamp(s, 32767);
            chip->stack_at = (chip->stack_at + 1) & 63;
            if (!s)
                continue;
            if (mix & 7)
                chip->dsp.mixs[mix >> 3 & 15] += (s32)((float)s * 16 * send(mix & 7));
            put_out(&left, &right, s, VOICE(n, 0x16) >> 8);
        }
        chip->dsp.exts[0] = cd ? cd[i * 2] : 0;
        chip->dsp.exts[1] = cd ? cd[i * 2 + 1] : 0;
        if (chip->dsp.steps)
            dsp_run();
        for (n = 0; n < 18; n++) {
            const s32 s = n < 16 ? chip->dsp.steps ? chip->dsp.efreg[n] : 0 : chip->dsp.exts[n - 16];
            if (s)
                put_out(&left, &right, s, VOICE(n, 0x16) & 255);
        }
        all = scsp_level();
        out[i * 2] = (s16)clamp((s32)(left * all), 32767);
        out[i * 2 + 1] = (s16)clamp((s32)(right * all), 32767);
    }
}

/* ---- a second chip ---- */

Chip *scsp_copy(void)
{
    Chip *c = malloc(sizeof *c);

    if (c)
        *c = *chip;
    return c;
}

void scsp_restore(Chip *to, const Chip *from) { *to = *from; }

void scsp_use(Chip *c, u32 its_ram)
{
    chip = c ? c : &first;
    ram = c ? its_ram : SOUND_RAM;
}
