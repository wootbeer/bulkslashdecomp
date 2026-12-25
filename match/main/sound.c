#include "game.h"

extern u8 sub_0600D35C(void), sub_0600D308(void), sound_change_map(u8 map);
extern s16 data_06022080;
extern void slSynch(void);

u8 sub_06006494(u8 map)
{
    return sub_0600D35C();
}

u8 sub_060064AC(u8 map)
{
    return sub_0600D308();
}

u8 sub_060064C4(u8 map)
{
    data_06022080 = map;
    return sound_change_map(map);
}

void sub_060064E8(u8 map)
{
    while (sub_06006494(map) == 1)
        slSynch();
    do
        slSynch();
    while (sub_060064AC(map) == 1);
    do
        slSynch();
    while (sub_060064C4(map) == 1);
}
