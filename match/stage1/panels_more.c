/* Panels more */
#include "stage.h"

extern u8 data_06034C34[];
extern void fill_text(), memcpy();
extern s32 slLocate();

void clear_radar(void)
{
    u8 values[48];

    memcpy(values, data_06034C34, 48);
    fill_text(slLocate(31, 66), 8, 8, 0x3500);
}
