/* Chain */
#include "stage.h"

typedef struct { s16 f0; s16 f2; s16 f4; u8 pad0[2]; s32 f8; s32 f12; } Given_clear_gauge;
typedef struct { u16 x[6]; } Given_draw_gauge;
typedef struct { s32 x[3]; } Block12;
extern s32 slMulFX(), text_locate();
extern s16 stage_result, chain_shown, chain_count, data_0605F792, data_06067D72, data_060682E2, paused;
extern s32 chain_points, data_0605A740, data_060682E8;
extern s32 text_locate(), slDispSprite(), slMulFX(), slSin();

void clear_gauge(extra)
    Given_clear_gauge extra;
{
    s16 *text;
    s16 i;

    text = text_locate((u8)extra.f0, (u8)extra.f2);
    for (i = 0; i < (u16)extra.f4 + 2; i++) {
        *text = 0;
        text++;
    }
}

void draw_gauge(Gauge gauge)
{
    s16 *text;
    u32 dots;
    s16 full, i;

    if (stage_result < 0) {
        clear_gauge(gauge);
        return;
    }
    text = text_locate((u8)gauge.column, (u8)gauge.row);
    text[0] = 0x1CC;
    text[gauge.length + 1] = 0x1CE;
    text++;
    dots = (u32)slMulFX(gauge.amount, gauge.length * 8 << 16) >> 16;
    full = dots >> 3;
    i = full;
    if (i)
        while (i > 0) {
            *(text++) = (gauge.color << 12) | 0x1E0;
            i--;
        }
    i = dots & 7;
    if (i) {
        *(text++) = (gauge.color << 12) | (0x1E8 - i);
        full++;
    }
    i = gauge.length - full;
    if (i)
        while (i > 0) {
            *(text++) = 0x1E8;
            i--;
        }
}

void reset_chain(void)
{
    chain_shown = 0;
}

void draw_kills(s16 count, s32 x)
{
    s32 kills = count;
    s32 at[4];
    s16 digit[6] = {0, 128, 0x4180, 0, 2562};
    s16 word[6] = {675, 128, 0x4180, 0, 2562};
    s32 n;

    at[0] = x;
    at[1] = -0x100000;
    at[2] = 0x460000;
    at[3] = 0x10000;
    n = kills / 10;
    if ((s16)n) {
        digit[0] = n + 665;
        slDispSprite(at, digit, 0);
    }
    at[0] += 0x100000;
    digit[0] = kills % 10 + 665;
    slDispSprite(at, digit, 0);
    at[0] += 0x280000;
    at[1] += 0x40000;
    slDispSprite(at, word, 0);
}

void draw_points(s32 number)
{
    s32 values[4];
    s32 values2[7];
    s16 values3[6];
    s32 value, i, value2;

    values2[0] = 10000000;
    values2[1] = 1000000;
    values2[2] = 100000;
    values2[3] = 10000;
    values2[4] = 1000;
    values2[5] = 100;
    values2[6] = 10;
    values3[0] = 0;
    values3[1] = 128;
    values3[2] = 0x4180;
    values3[3] = 0;
    values3[4] = 2562;
    values[0] = 0x100000;
    values[1] = -0x100000;
    values[2] = 0x460000;
    values[3] = 0x10000;
    value = 0;
    for (i = 0; i <= 6; i++) {
        value2 = (u32)number / values2[i];
        if (value2)
            value = 1;
        if (value) {
            values3[0] = value2 + 665;
            slDispSprite(values, values3, 0);
        }
        number -= value2 * values2[i];
        values[0] = values[0] + 0x100000;
    }
    values3[0] = number + 665;
    slDispSprite(values, values3, 0);
    values[0] = values[0] + 0x100000;
    values3[0] = 665;
    slDispSprite(values, values3, 0);
}

void chain_step(void)
{
    switch (data_0605F792) {
    case 0:
        if (data_06067D72 && !paused)
            data_06067D72--;
        if (data_060682E8 > 0x400000)
            data_060682E8 -= 0x80000;
        data_060682E8 = 0xA80000;
        data_060682E8 = 0xA80000 - slMulFX(0x680000, slSin((s16)((-data_06067D72 + 8) * 2048)));
        if (!chain_count && !data_06067D72) {
            data_0605F792++;
            data_0605A740 = chain_points;
            data_06067D72 = 32;
        }
        draw_kills(data_060682E2, data_060682E8);
        break;
    case 1:
        if (data_06067D72 && !paused)
            data_06067D72--;
        if (!data_06067D72)
            chain_shown = 0;
        if (data_06067D72 > 8 || data_06067D72 & 1)
            draw_points(data_0605A740);
        break;
    }
}

void chain_task(void)
{
    if (chain_count > 1) {
        if (!chain_shown) {
            data_0605F792 = 0;
            chain_shown = 1;
            data_06067D72 = 8;
            data_060682E8 = 0xA80000;
        }
        data_060682E2 = chain_count;
    }
    if (chain_shown)
        chain_step();
}
