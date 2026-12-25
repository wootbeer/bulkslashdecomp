/* Turning */
#include "stage.h"

extern ObjectAxes objects[];

s32 turn_angle(s16 angle, s16 to, s16 step)
{
    if (angle != to)
        if ((u16)(angle - to) <= 0x7FFF) {
            angle -= step;
            if ((u16)(angle - to) > 0x8000)
                angle = to;
        } else {
            angle += step;
            if ((u16)(angle - to) <= 0x7FFF)
                angle = to;
        }
    return angle;
}

s32 turn_angle_limited(s16 angle, s16 to, s16 step, s16 lowest)
{
    if (angle != to)
        if (angle > to) {
            if (angle > -lowest) {
                angle -= step;
                if (angle < to)
                    angle = to;
            }
        } else if (angle < lowest) {
            angle += step;
            if (angle > to)
                angle = to;
        }
    return angle;
}

s32 turn_angle_smooth(s16 angle, s16 to)
{
    s32 d;

    if (angle != to)
        if ((u16)(angle - to) <= 0x7FFF) {
            d = (u16)(angle - to) >> 3;
            if (d < 512)
                d = 512;
            angle -= d;
            if ((u16)(angle - to) > 0x8000)
                angle = to;
        } else {
            d = (u32)(-((u16)(angle - to)) & 0x7FFF) >> 3;
            if (d < 512)
                d = 512;
            angle += d;
            if ((u16)(angle - to) <= 0x7FFF)
                angle = to;
        }
    return angle;
}

s32 slow_down_axis(s8 number, s32 index, s32 how_much)
{
    s32 moving;

    moving = 0;
    if (objects[number].speed[index]) {
        if (objects[number].speed[index] < 0) {
            objects[number].speed[index] += how_much;
            if (objects[number].speed[index] > 0)
                objects[number].speed[index] = 0;
        } else {
            objects[number].speed[index] -= how_much;
            if (objects[number].speed[index] < 0)
                objects[number].speed[index] = 0;
        }
        moving = -1;
    }
    return moving;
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
