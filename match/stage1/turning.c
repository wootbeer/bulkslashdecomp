/* Turning */
#include "stage.h"

extern s32 slow_down_axis();

s32 turn_angle(s16 result, s16 value, s16 amount)
{
    if (result != value)
        if ((u16)(result - value) <= 0x7FFF) {
            result -= amount;
            if ((u16)(result - value) > 0x8000)
                result = value;
        } else {
            result += amount;
            if ((u16)(result - value) <= 0x7FFF)
                result = value;
        }
    return result;
}

s32 turn_angle_limited(s16 result, s16 value, s16 amount, s16 mode)
{
    if (result != value)
        if (result > value) {
            if (result > -mode) {
                result -= amount;
                if (result < value)
                    result = value;
            }
        } else if (result < mode) {
            result += amount;
            if (result > value)
                result = value;
        }
    return result;
}

void slow_down_x(s8 which, s32 value)
{
    slow_down_axis(which, 0, value);
}

void slow_down_y(s8 which, s32 value)
{
    slow_down_axis(which, 1, value);
}

void slow_down_z(s8 which, s32 value)
{
    slow_down_axis(which, 2, value);
}

s32 slow_down(s8 which, s32 value2)
{
    s32 slow_down_axis2, value;

    slow_down_axis2 = slow_down_axis(which, 0, value2);
    value = slow_down_axis2 | slow_down_axis(which, 1, value2);
    return slow_down_axis(which, 2, value2) | value;
}
