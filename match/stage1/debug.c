/* Debug */
#include "stage.h"

extern u8 data_06043D7C[];
extern void slPrint();
extern s32 text_locate();

void debug_clear(u16 which, u16 value)
{
    u8 i;

    for (i = 0; i <= 7; i++)
        slPrint(data_06043D7C, text_locate((u8)which, (u8)(i + value)));
}
