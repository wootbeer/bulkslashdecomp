/* SGL's matrices and arithmetic: 16.16 numbers, angles of 16 bits. The same results to the last bit (tests/library.c). */
#include <math.h>
#include <stdlib.h>
#include "port.h"
#include "../gen/addresses.h"

#define MATRIX r32u(SGL + 28)
#define DEPTH (SGL + 32)            /* how many matrices are pushed */
#define FX(sum) ((u32)((sum) >> 16))

static s64 mul(u32 a, u32 b) { return (s64)(s32)a * (s32)b; }

u32 slMulFX(u32 a, u32 b) { return FX(mul(a, b)); }

/* of / by */
u32 slDivFX(u32 by, u32 of)
{
    s64 n = (s64)(s32)of * 65536, q;

    if (!by)
        return (s32)of < 0 ? 0x80000000u : 0x7FFFFFFFu;
    q = n / (s32)by;
    return q > INT32_MAX ? 0x7FFFFFFFu : q < INT32_MIN ? 0x80000000u : (u32)q;
}

/* A quarter of a wave; the last bit of the angle isn't used, and what is behind the 16 bits is cut off */
u32 slSin(u32 angle)
{
    static u32 quarter[0x2001];
    u32 i = angle >> 1 & 0x3FFF, v;

    if (!quarter[0x2000]) {
        for (v = 0; v < 0x2000; v++)
            quarter[v] = (u32)(sin(v * 3.14159265358979323846 / 0x4000) * 65536.0);
        quarter[0x2000] = 65536;
    }
    v = quarter[i > 0x2000 ? 0x4000 - i : i];
    return angle & 0x8000 ? 0u - v : v;
}

u32 slCos(u32 angle) { return slSin(angle + 0x4000); }

u32 game_abs(u32 value) { return (s32)value < 0 ? 0u - value : value; }

u32 slPushMatrix(void)
{
    if (r8s(DEPTH) >= 20)
        return 0;
    w8u(DEPTH, r8u(DEPTH) + 1u);
    copy(MATRIX + 48, MATRIX, 48);
    w32u(SGL + 28, MATRIX + 48);
    return 1;
}

u32 slPopMatrix(void)
{
    if (r8s(DEPTH) <= 0)
        return 0;
    objects_drawn();
    w8u(DEPTH, r8u(DEPTH) - 1u);
    w32u(SGL + 28, MATRIX - 48);
    return 1;
}

u32 slTranslate(u32 x, u32 y, u32 z)
{
    const u32 m = MATRIX;
    int i;

    for (i = 0; i < 3; i++) {
        const u32 r = m + (u32)i * 16;
        w32u(r + 12, r32u(r + 12) + FX(mul(r32u(r), x) + mul(r32u(r + 4), y) + mul(r32u(r + 8), z)));
    }
    return 0;
}

u32 slScale(u32 x, u32 y, u32 z)
{
    const u32 m = MATRIX, by[3] = { x, y, z };
    int i, j;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++) {
            const u32 a = m + (u32)(i * 16 + j * 4);
            w32u(a, FX(mul(r32u(a), by[j])));
        }
    return 0;
}

/* The columns a and b turned into each other */
static void turn(int a, int b, u32 sine, u32 cosine)
{
    const u32 m = MATRIX;
    int i;

    for (i = 0; i < 3; i++) {
        const u32 pa = m + (u32)(i * 16 + a * 4), pb = m + (u32)(i * 16 + b * 4);
        const u32 va = r32u(pa), vb = r32u(pb);
        w32u(pa, FX(mul(va, cosine) + mul(vb, sine)));
        w32u(pb, FX(mul(vb, cosine) - mul(va, sine)));
    }
}

u32 slRotX(u32 angle) { turn(1, 2, slSin(angle), slCos(angle)); return 0; }
u32 slRotY(u32 angle) { turn(2, 0, slSin(angle), slCos(angle)); return 0; }
u32 slRotZ(u32 angle) { turn(0, 1, slSin(angle), slCos(angle)); return 0; }

/* A matrix in the game's memory has its columns one after the other, then its place */
u32 slMultiMatrix(u32 by)
{
    const u32 m = MATRIX;
    u32 r[3], out[4];
    int i, j;

    for (i = 0; i < 3; i++) {
        const u32 row = m + (u32)i * 16;
        for (j = 0; j < 3; j++)
            r[j] = r32u(row + (u32)j * 4);
        for (j = 0; j < 4; j++) {
            const u32 c = by + (u32)j * 12;
            out[j] = FX(mul(r[0], r32u(c)) + mul(r[1], r32u(c + 4)) + mul(r[2], r32u(c + 8)));
        }
        out[3] += r32u(row + 12);
        for (j = 0; j < 4; j++)
            w32u(row + (u32)j * 4, out[j]);
    }
    return 0;
}

u32 slGetMatrix(u32 to)
{
    int i, j;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 4; j++)
            w32u(to + (u32)(j * 12 + i * 4), r32u(MATRIX + (u32)(i * 16 + j * 4)));
    return 0;
}

u32 slLoadMatrix(u32 from)
{
    int i, j;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 4; j++)
            w32u(MATRIX + (u32)(i * 16 + j * 4), r32u(from + (u32)(j * 12 + i * 4)));
    return 0;
}

u32 slCalcPoint(u32 x, u32 y, u32 z, u32 to)
{
    u32 out[3];
    int i;

    for (i = 0; i < 3; i++) {
        const u32 r = MATRIX + (u32)i * 16;
        out[i] = FX(mul(r32u(r), x) + mul(r32u(r + 4), y) + mul(r32u(r + 8), z)) + r32u(r + 12);
    }
    for (i = 0; i < 3; i++)
        w32u(to + (u32)i * 4, out[i]);
    return 0;
}
