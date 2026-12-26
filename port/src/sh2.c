/* A small SH-2. The routines of Sega's libraries that src/ has no C for yet are run by it, from the player's disc;
 * and tests/library.c checks the ones that have C against the originals with it. The game itself is never run by it. */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include "port.h"

#define BACK 0x07E00000u        /* where a routine that is called from C returns to */

static u32 R[16], GBR = 0x060FFC00u, VBR = 0x06000000u, MACH, MACL, PR;
static u32 T, S, Q, M;
u32 sh2_steps;

/* Of the chip's own devices the libraries need the division unit and the copying */
static u32 load(u32 a)
{
    if (a >= 0xFFFFFF00u && a < 0xFFFFFF40u)
        a &= ~0x20u;
    return r32u(a);
}

/* The CPU's own copying: done as soon as it is told to start */
static void dma(u32 c)
{
    static const int sizes[4] = { 1, 2, 4, 16 };
    const u32 how = r32u(c + 12);
    const int size = sizes[how >> 10 & 3];
    const int to_step = (how >> 14 & 3) == 1 ? size : (how >> 14 & 3) == 2 ? -size : 0;
    const int from_step = (how >> 12 & 3) == 1 ? size : (how >> 12 & 3) == 2 ? -size : 0;
    u32 from = r32u(c), to = r32u(c + 4), count = r32u(c + 8) & 0xFFFFFF;

    if ((how & 3) != 1 || (r32u(0xFFFFFFB0u) & 7) != 1)
        return;
    if (size == 16)
        count = (count + 3) / 4;                    /* it counts longs */
    for (; count; count--) {
        copy(to, from, (u32)size);
        to += (u32)to_step;
        from += (u32)(size == 16 ? 16 : from_step);
    }
    w32u(c, from);
    w32u(c + 4, to);
    w32u(c + 8, 0);
    w32u(c + 12, how | 2);
}

static void store(u32 a, u32 v)
{
    if (a < 0xFFFFFF00u) {
        w32u(a, v);
        return;
    }
    if (a < 0xFFFFFF40u)
        a &= ~0x20u;
    w32u(a, v);
    if (a == 0xFFFFFF8Cu || a == 0xFFFFFFB0u)
        dma(0xFFFFFF80u);
    if (a == 0xFFFFFF9Cu || a == 0xFFFFFFB0u)
        dma(0xFFFFFF90u);
    if (a == 0xFFFFFF04u || a == 0xFFFFFF14u) {
        s32 by = r32s(0xFFFFFF00u);
        s64 of = a == 0xFFFFFF04u ? (s32)v : (s64)((u64)r32u(0xFFFFFF10u) << 32 | v);
        s64 q = by ? of / by : of < 0 ? INT32_MIN : INT32_MAX;
        if (q > INT32_MAX)
            q = INT32_MAX;
        if (q < INT32_MIN)
            q = INT32_MIN;
        w32u(0xFFFFFF04u, (u32)q);
        w32u(0xFFFFFF14u, (u32)q);
        w32u(0xFFFFFF1Cu, (u32)q);
        w32u(0xFFFFFF10u, by ? (u32)(of % by) : 0);
        w32u(0xFFFFFF18u, by ? (u32)(of % by) : 0);
    }
}

static void step(u32 pc, u32 *next);

static void delayed(u32 pc, u32 *next, u32 to)
{
    u32 n;
    step(pc + 2, &n);
    *next = to;
}

static void mac(s64 v)
{
    s64 sum = (s64)((u64)MACH << 32 | MACL) + v;
    MACH = (u32)(sum >> 32);
    MACL = (u32)sum;
}

static void step(u32 pc, u32 *next)
{
    const u32 op = r16u(pc), n = op >> 8 & 15, m = op >> 4 & 15, d = op & 15, i = op & 255;
    const s32 si = (s8)i;
    u32 a, b;
    u64 u;

    sh2_steps++;
    *next = pc + 2;
    switch (op >> 12) {
    case 0:
        switch (d) {
        case 2:
            R[n] = m == 0 ? T | S << 1 | Q << 8 | M << 9 : m == 1 ? GBR : VBR;
            return;
        case 3:
            if (m == 0) {
                a = pc + 4 + R[n];
                PR = pc + 4;
                delayed(pc, next, a);
            } else
                delayed(pc, next, pc + 4 + R[n]);
            return;
        case 4: w8u(R[0] + R[n], R[m]); return;
        case 5: w16u(R[0] + R[n], R[m]); return;
        case 6: store(R[0] + R[n], R[m]); return;
        case 7: MACL = R[n] * R[m]; return;
        case 8:
            if (m == 0) T = 0;
            else if (m == 1) T = 1;
            else MACH = MACL = 0;
            return;
        case 9:
            if (m == 1) T = Q = M = 0;
            else if (m == 2) R[n] = T;
            return;
        case 10: R[n] = m == 0 ? MACH : m == 1 ? MACL : PR; return;
        case 11:
            if (m == 0) delayed(pc, next, PR);
            return;
        case 12: R[n] = (u32)(s32)r8s(R[0] + R[m]); return;
        case 13: R[n] = (u32)(s32)r16s(R[0] + R[m]); return;
        case 14: R[n] = load(R[0] + R[m]); return;
        case 15:
            a = load(R[n]); R[n] += 4;
            b = load(R[m]); R[m] += 4;
            mac((s64)(s32)a * (s32)b);
            return;
        }
        break;
    case 1: store(R[n] + d * 4, R[m]); return;
    case 2:
        switch (d) {
        case 0: w8u(R[n], R[m]); return;
        case 1: w16u(R[n], R[m]); return;
        case 2: store(R[n], R[m]); return;
        case 4: a = R[m]; R[n] -= 1; w8u(R[n], a); return;
        case 5: a = R[m]; R[n] -= 2; w16u(R[n], a); return;
        case 6: a = R[m]; R[n] -= 4; store(R[n], a); return;
        case 7: Q = R[n] >> 31; M = R[m] >> 31; T = Q ^ M; return;
        case 8: T = !(R[n] & R[m]); return;
        case 9: R[n] &= R[m]; return;
        case 10: R[n] ^= R[m]; return;
        case 11: R[n] |= R[m]; return;
        case 12:
            a = R[n] ^ R[m];
            T = !(a >> 24) || !(a >> 16 & 255) || !(a >> 8 & 255) || !(a & 255);
            return;
        case 13: R[n] = R[m] << 16 | R[n] >> 16; return;
        case 14: MACL = (u32)(u16)R[n] * (u16)R[m]; return;
        case 15: MACL = (u32)((s32)(s16)R[n] * (s16)R[m]); return;
        }
        break;
    case 3:
        switch (d) {
        case 0: T = R[n] == R[m]; return;
        case 2: T = R[n] >= R[m]; return;
        case 3: T = (s32)R[n] >= (s32)R[m]; return;
        case 4: {
            u32 oldq = Q, x;
            Q = R[n] >> 31;
            R[n] = R[n] << 1 | T;
            x = R[n];
            if (oldq == M) {
                R[n] -= R[m];
                a = R[n] > x;
            } else {
                R[n] += R[m];
                a = R[n] < x;
            }
            Q = Q ^ a ^ M;
            T = Q == M;
            return;
        }
        case 5: u = (u64)R[n] * R[m]; MACH = (u32)(u >> 32); MACL = (u32)u; return;
        case 6: T = R[n] > R[m]; return;
        case 7: T = (s32)R[n] > (s32)R[m]; return;
        case 8: R[n] -= R[m]; return;
        case 10: u = (u64)R[n] - R[m] - T; R[n] = (u32)u; T = u >> 32 & 1; return;
        case 11: a = R[n] - R[m]; T = ((R[n] ^ R[m]) & (R[n] ^ a)) >> 31; R[n] = a; return;
        case 12: R[n] += R[m]; return;
        case 13: u = (u64)((s64)(s32)R[n] * (s32)R[m]); MACH = (u32)(u >> 32); MACL = (u32)u; return;
        case 14: u = (u64)R[n] + R[m] + T; R[n] = (u32)u; T = u >> 32 & 1; return;
        case 15: a = R[n] + R[m]; T = (~(R[n] ^ R[m]) & (R[n] ^ a)) >> 31; R[n] = a; return;
        }
        break;
    case 4:
        if (d == 15) {
            a = (u32)(s32)r16s(R[n]); R[n] += 2;
            b = (u32)(s32)r16s(R[m]); R[m] += 2;
            mac((s64)((s32)a * (s32)b));
            return;
        }
        switch (i) {
        case 0x00: case 0x20: T = R[n] >> 31; R[n] <<= 1; return;
        case 0x01: T = R[n] & 1; R[n] >>= 1; return;
        case 0x21: T = R[n] & 1; R[n] = (u32)((s32)R[n] >> 1); return;
        case 0x04: T = R[n] >> 31; R[n] = R[n] << 1 | T; return;
        case 0x05: T = R[n] & 1; R[n] = R[n] >> 1 | T << 31; return;
        case 0x24: a = R[n] >> 31; R[n] = R[n] << 1 | T; T = a; return;
        case 0x25: a = R[n] & 1; R[n] = R[n] >> 1 | T << 31; T = a; return;
        case 0x08: R[n] <<= 2; return;
        case 0x18: R[n] <<= 8; return;
        case 0x28: R[n] <<= 16; return;
        case 0x09: R[n] >>= 2; return;
        case 0x19: R[n] >>= 8; return;
        case 0x29: R[n] >>= 16; return;
        case 0x10: T = --R[n] == 0; return;
        case 0x11: T = (s32)R[n] >= 0; return;
        case 0x15: T = (s32)R[n] > 0; return;
        case 0x02: R[n] -= 4; store(R[n], MACH); return;
        case 0x12: R[n] -= 4; store(R[n], MACL); return;
        case 0x22: R[n] -= 4; store(R[n], PR); return;
        case 0x03: R[n] -= 4; store(R[n], T | S << 1 | Q << 8 | M << 9); return;
        case 0x13: R[n] -= 4; store(R[n], GBR); return;
        case 0x23: R[n] -= 4; store(R[n], VBR); return;
        case 0x06: MACH = load(R[n]); R[n] += 4; return;
        case 0x16: MACL = load(R[n]); R[n] += 4; return;
        case 0x26: PR = load(R[n]); R[n] += 4; return;
        case 0x07: a = load(R[n]); R[n] += 4; T = a & 1; S = a >> 1 & 1; Q = a >> 8 & 1; M = a >> 9 & 1; return;
        case 0x17: GBR = load(R[n]); R[n] += 4; return;
        case 0x27: VBR = load(R[n]); R[n] += 4; return;
        case 0x0A: MACH = R[n]; return;
        case 0x1A: MACL = R[n]; return;
        case 0x2A: PR = R[n]; return;
        case 0x0E: a = R[n]; T = a & 1; S = a >> 1 & 1; Q = a >> 8 & 1; M = a >> 9 & 1; return;
        case 0x1E: GBR = R[n]; return;
        case 0x2E: VBR = R[n]; return;
        case 0x0B: a = R[n]; PR = pc + 4; delayed(pc, next, a); return;
        case 0x2B: a = R[n]; delayed(pc, next, a); return;
        case 0x1B: a = r8u(R[n]); T = a == 0; w8u(R[n], a | 0x80); return;
        }
        break;
    case 5: R[n] = load(R[m] + d * 4); return;
    case 6:
        switch (d) {
        case 0: R[n] = (u32)(s32)r8s(R[m]); return;
        case 1: R[n] = (u32)(s32)r16s(R[m]); return;
        case 2: R[n] = load(R[m]); return;
        case 3: R[n] = R[m]; return;
        case 4: a = (u32)(s32)r8s(R[m]); R[m] += 1; R[n] = a; return;
        case 5: a = (u32)(s32)r16s(R[m]); R[m] += 2; R[n] = a; return;
        case 6: a = load(R[m]); R[m] += 4; R[n] = a; return;
        case 7: R[n] = ~R[m]; return;
        case 8: R[n] = (R[m] & 0xFFFF0000u) | (R[m] >> 8 & 255) | (R[m] & 255) << 8; return;
        case 9: R[n] = R[m] >> 16 | R[m] << 16; return;
        case 10: u = 0ull - R[m] - T; R[n] = (u32)u; T = u >> 32 & 1; return;
        case 11: R[n] = 0u - R[m]; return;
        case 12: R[n] = R[m] & 255; return;
        case 13: R[n] = R[m] & 0xFFFF; return;
        case 14: R[n] = (u32)(s32)(s8)R[m]; return;
        case 15: R[n] = (u32)(s32)(s16)R[m]; return;
        }
        break;
    case 7: R[n] += (u32)si; return;
    case 8:
        a = pc + 4 + (u32)(si * 2);
        switch (n) {
        case 0: w8u(R[m] + d, R[0]); return;
        case 1: w16u(R[m] + d * 2, R[0]); return;
        case 4: R[0] = (u32)(s32)r8s(R[m] + d); return;
        case 5: R[0] = (u32)(s32)r16s(R[m] + d * 2); return;
        case 8: T = R[0] == (u32)si; return;
        case 9: if (T) *next = a; return;
        case 11: if (!T) *next = a; return;
        case 13: if (T) delayed(pc, next, a); return;
        case 15: if (!T) delayed(pc, next, a); return;
        }
        break;
    case 9: R[n] = (u32)(s32)r16s(pc + 4 + i * 2); return;
    case 10: case 11:
        a = pc + 4 + (u32)((s32)(op << 20) >> 19);
        if (op >> 12 == 11)
            PR = pc + 4;
        delayed(pc, next, a);
        return;
    case 12:
        switch (n) {
        case 0: w8u(GBR + i, R[0]); return;
        case 1: w16u(GBR + i * 2, R[0]); return;
        case 2: w32u(GBR + i * 4, R[0]); return;
        case 3: return;                 /* trapa */
        case 4: R[0] = (u32)(s32)r8s(GBR + i); return;
        case 5: R[0] = (u32)(s32)r16s(GBR + i * 2); return;
        case 6: R[0] = r32u(GBR + i * 4); return;
        case 7: R[0] = ((pc + 4) & ~3u) + i * 4; return;
        case 8: T = !(R[0] & i); return;
        case 9: R[0] &= i; return;
        case 10: R[0] ^= i; return;
        case 11: R[0] |= i; return;
        case 12: T = !(r8u(GBR + R[0]) & i); return;
        case 13: w8u(GBR + R[0], r8u(GBR + R[0]) & i); return;
        case 14: w8u(GBR + R[0], r8u(GBR + R[0]) ^ i); return;
        case 15: w8u(GBR + R[0], r8u(GBR + R[0]) | i); return;
        }
        break;
    case 13: R[n] = r32u(((pc + 4) & ~3u) + i * 4); return;
    case 14: R[n] = (u32)si; return;
    }
    fprintf(stderr, "sh2: %04X at %08X is no instruction\n", op, pc);
    abort();
}

/* Runs the routine at an address with count arguments. A routine it calls that has C is done by the C, unless only. */
u32 sh2_run(u32 address, int only, int count, const u32 *args)
{
    u32 kept[16], kept_pr = PR, sp = guest_sp, pc = address, next, was;
    int i;

    memcpy(kept, R, sizeof kept);
    R[15] = guest_sp & ~3u;
    if (count > 4)
        R[15] -= (u32)(count - 4) * 4;
    for (i = 0; i < count; i++)
        if (i < 4)
            R[4 + i] = args[i];
        else
            w32u(R[15] + (u32)(i - 4) * 4, args[i]);
    PR = BACK;
    while (pc != BACK) {
        was = PR;
        step(pc, &next);
        if (!only && PR != was && PR == pc + 4 && next != pc + 4) {
            if (routine_at(next) || (next >= HOST_CALLS && next < HOST_CALLS + 0x1000)) {
                guest_sp = R[15];
                R[0] = call_at(next, R[4], R[5], R[6], R[7], r32u(R[15]), r32u(R[15] + 4), r32u(R[15] + 8), r32u(R[15] + 12));
                next = pc + 4;
            }
        }
        pc = next;
    }
    was = R[0];
    memcpy(R, kept, sizeof kept);
    PR = kept_pr;
    guest_sp = sp;
    return was;
}

u32 library(u32 address, int count, ...)
{
    u32 args[16];
    va_list v;
    int i;

    va_start(v, count);
    for (i = 0; i < count; i++)
        args[i] = va_arg(v, u32);
    va_end(v);
    return sh2_run(address, 0, count, args);
}
