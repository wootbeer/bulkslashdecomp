/* Chain */
#include "stage.h"

typedef struct { s16 f0; s16 f2; s16 f4; u8 pad0[2]; s32 f8; s32 f12; } Given_clear_gauge;
extern s16 chain_shown, chain_count, data_0605F792, data_06067D72, data_060682E2, paused;
extern s32 chain_points, data_0605A740, data_060682E8;
extern s32 text_locate(), slMulFX(), slSin();
extern void draw_kills(), draw_points();

void clear_gauge(Given_clear_gauge extra)
{
    s16 *text;
    s16 i;

    text = text_locate((u8)extra.f0, (u8)extra.f2);
    for (i = 0; i < (u16)extra.f4 + 2; i++) {
        *text = 0;
        text++;
    }
}

void reset_chain(void)
{
    chain_shown = 0;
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
