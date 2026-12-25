/* Radar */
#include "stage.h"

extern Target targets[16];
extern s8 object_destroyed[];
extern s16 targets_left, camera;
extern Player player;
extern s32 big_map_shown;
extern s32 slDispSprite(), slMulFX();

s32 check_target(s16 number2)
{
    s16 on2;
    s32 result;

    on2 = targets[number2].on;
    result = 0;
    if (on2) {
        result = 1;
        if (on2 > 0) {
            if (on2 > 2)
                result = 0;
            if (object_destroyed[(u16)targets[number2].number])
                result = 0;
            if ((u16)targets[number2].number == 255) {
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

void draw_player_on_map(void)
{
    s32 values[4];
    s16 values2[6];
    s16 yaw2;

    values2[0] = 567;
    values2[1] = 128;
    values2[2] = 0x4140;
    values2[3] = 0;
    values2[4] = 2562;
    values[0] = 0x780000;
    values[1] = -0x400000;
    values[3] = 0x7FFF;
    if (!big_map_shown) {
        values[0] += slMulFX(player.position.x - 0x20000000 >> 7, 43690);
        values[1] += slMulFX(0x20000000 - player.position.z >> 7, 43690);
        yaw2 = player.yaw;
        values[3] = 0xFFFF;
    } else
        yaw2 = 0;
    values[2] = 0x460000;
    slDispSprite(values, values2, yaw2);
}

void draw_map_targets(void)
{
    s32 values[4];
    s16 values2[6];
    s16 values3[6];
    s32 i, value;

    values2[0] = 2;
    values2[1] = 128;
    values2[2] = 0x4130;
    values2[3] = 0;
    values2[4] = 2562;
    values3[0] = 568;
    values3[1] = 128;
    values3[2] = 0x4110;
    values3[3] = 0;
    values3[4] = 2562;
    if ((u32)(camera & 3) <= 1) {
        values[2] = 0x460000;
        values[3] = 0xFFFF;
        if (!big_map_shown) {
            for (i = 0; i <= 15; i++) {
                if (targets[i].on && !object_destroyed[targets[i].number]) {
                    values[0] = targets[i].x - 0x20000000 >> 7;
                    values[1] = 0x20000000 - targets[i].z >> 7;
                    values[0] = slMulFX(values[0], 43690) + 0x780000;
                    values[1] = slMulFX(values[1], 43690) - 0x400000;
                    value = 1;
                    if (targets[i].number == 255 && targets_left != 1)
                        value = 0;
                    if (value) {
                        values3[0] = targets[i].map_x;
                        values3[2] = targets[i].map_y | 0x4000;
                        slDispSprite(values, values3, 0);
                    }
                }
            }
        } else {
            values[0] = 0x780000;
            values[1] = -0x400000;
            slDispSprite(values, values2, 0);
        }
        draw_player_on_map();
    }
}
