/* Chain */
#include "stage.h"

typedef struct { s16 f0; s16 f2; s16 f4; u8 pad0[2]; s32 f8; s32 f12; } Given_clear_gauge;
extern s16 chain_shown, chain_count, data_0605F792, data_06067D72, data_060682E2;
extern s32 data_060682E8;
extern s32 text_locate();
extern void chain_step();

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
