#include "game.h"

extern u16 pad_now, pad_before, pad_new, pad_now_copy, pad_new_copy;
extern u8 pads_connected;                /* pads connected */
extern u8 *pads;               /* pads: type, size, buttons */

void read_pad(void)
{
    pad_before = pad_now;
    if (pads_connected && pads[0] == 2)
        pad_now = *(u16 *)(pads + 2);
    else
        pad_now = 0xFFFF;
    pad_new = pad_now | ~pad_before;
    pad_now_copy = pad_now;
    pad_new_copy = pad_new;
}
