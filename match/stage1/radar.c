/* Radar */
#include "stage.h"

extern Target targets[16];
extern s8 object_destroyed[];
extern s16 targets_left;

s32 check_target(s16 target2)
{
    s16 on2;
    s32 result;

    on2 = targets[target2].on;
    result = 0;
    if (on2) {
        result = 1;
        if (on2 > 0) {
            if (on2 > 2)
                result = 0;
            if (object_destroyed[(u16)targets[target2].number])
                result = 0;
            if ((u16)targets[target2].number == 255) {
                if (targets_left != 1)
                    result = 0;
                return result;
            }
            return result;
        }
        return result;
    }
    return result;
}
