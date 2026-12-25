/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 slDivFX();
typedef struct { s32 f0; s32 f4; s32 f8; s32 f12; s32 f16; u8 pad0[4]; s16 f24; s16 f26; } Of_data_0605A690;
extern s16 navigator, navigator_level, items_made, items_taken, player_energy;
extern s32 score, time_left;
extern struct { s32 score; s32 unknown_04; u32 made, broken, hits; } data_0605A690;
s16 raise_navigator_level(void)
{
    s16 before;
    s32 raised;
    s32 step, ratio;

if (navigator < 0)
    return 0;
    before = navigator_level;
    switch (navigator) {
    case 0:
        step = 0x1000;
        if (navigator_level > 0x2000)
            step = 0xC00;
        if (data_0605A690.made > data_0605A690.broken)
            navigator_level += step;
        else {
            ratio = slDivFX(data_0605A690.broken << 8, data_0605A690.made << 8);
            navigator_level += (u32)(ratio * (step >> 1)) >> 16;
        }
        break;
    case 1:
        ratio = score - data_0605A690.score;
        step = navigator_level > 0x2000 ? 40000 : 30000;
        if (ratio > step)
            navigator_level += 0xC00;
        else if (step > 0) {
            step <<= 12;
            ratio <<= 12;
            ratio = slDivFX(step, ratio);
            navigator_level += (u32)(ratio * 0x800) >> 16;
        }
        break;
    case 2:
        step = 0xC00;
        if (navigator_level > 0x2000)
            step = 0x800;
        if (data_0605A690.broken > data_0605A690.made)
            navigator_level += step;
        else {
            ratio = slDivFX(data_0605A690.made << 8, data_0605A690.broken << 8);
            navigator_level += (u32)(ratio * (step >> 1)) >> 16;
        }
        break;
    case 3:
        step = navigator_level > 0x2000 ? 0xC00 : 0x800;
        if (time_left > 12599)
            navigator_level += step;
        else {
            ratio = slDivFX(0x46500000, time_left << 16);
            navigator_level += (u32)(ratio * step) >> 16;
        }
        break;
    case 4:
        if (items_taken > 20 && items_made >= items_taken) {
            step = navigator_level > 0x2000 ? 0xC00 : 0x800;
            ratio = slDivFX(items_made << 16, items_taken << 16);
            if (ratio > 0xBFFF)
                navigator_level += step;
            else
                navigator_level += (u32)(ratio * step) >> 16;
        }
        break;
    case 5:
        step = navigator_level > 0x2000 ? 0xC00 : 0x800;
        ratio = slDivFX(0x10000000, player_energy << 16);
        if (ratio > 0xC000)
            navigator_level += step;
        else
            navigator_level += (u32)(ratio * step) >> 16;
        break;
    case 6:
        step = navigator_level > 0x2000 ? 0xC00 : 0x800;
        if (data_0605A690.hits > 50)
            navigator_level += step;
        else if (data_0605A690.hits) {
            ratio = slDivFX(0x400000, data_0605A690.hits << 16);
            navigator_level += (u32)(ratio * step) >> 16;
        }
        break;
    }
    if (navigator_level > 0x4000)
        navigator_level = 0x4000;
raised = 0;
if ((s16)(before & 0x2000) != (s16)(navigator_level & 0x2000))
    raised = 1;
return raised;
}
