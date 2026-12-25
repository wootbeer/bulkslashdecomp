/* Menu tools more */
#include "menu.h"

extern s16 menu_pad_history[];
extern u16 menu_pad_history_at, menu_pad_new, menu_pad_now;
extern s32 pads;
extern u8 pads_connected;

s32 read_menu_pad(void)
{
    s32 menu_pad_history2, i, value, value3;
    u16 result, value2;
    s16 menu_pad_history3;

    menu_pad_history2 = menu_pad_history_at - 1;
    if (menu_pad_history2 < 0)
        menu_pad_history2 = 7;
    if (pads_connected && (s32)(*((u8 *)pads) == 2))
        result = *((u16 *)(pads + 2));
    else
        result = 0xFFFF;
    menu_pad_now = result;
    menu_pad_new = ~menu_pad_history[menu_pad_history2] | result;
    menu_pad_history3 = menu_pad_history_at;
    menu_pad_history_at = menu_pad_history3 + 1;
    menu_pad_history[(u16)menu_pad_history3] = result;
    menu_pad_history_at = (menu_pad_history3 + 1) & 7;
    value2 = 0;
    for (i = 0; i <= 7; i++)
        value2 |= menu_pad_history[i];
    value3 = menu_pad_history2;
    value = value3 * 2;
    result = ~(*((s16 *)((u8 *)menu_pad_history + value))) | result;
    result = value2 & result;
    return result;
}
