#include "game.h"

extern s16 data_0602363C, data_06022082, data_06023638;

void sub_06006688(u8 x)
{
    data_0602363C = x;
}

void sub_0600669C(u8 x)
{
    data_06022082 = x;
}

void sub_060066B0(s16 step)
{
    if (data_06023638 == 0) {
        if (step == 0)
            step = 1;
        data_06023638 = -step;
    }
}
