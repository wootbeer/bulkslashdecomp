/* Panels more */
#include "stage.h"

extern u8 radar_texts[];
extern void fill_text(), memcpy();
extern s32 slLocate();

void clear_radar(void)
{
    u8 values[48];

    memcpy(values, radar_texts, 48);
    fill_text(slLocate(31, 66), 8, 8, 0x3500);
}
