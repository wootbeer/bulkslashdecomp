/* Radar */
#include "stage.h"

extern Target targets[16];
extern s8 object_destroyed[];
extern s16 targets_left, stage, data_0605A63A, paused, radar_dot_counts[];
extern Player player;
extern s32 big_map_shown, data_060596D8;
extern u8 bezier_points[];
extern u16 camera, pad_new, pad_now[], *radar_dots[], data_060B8A00[];
extern u32 slSquart();
extern s32 slDispSprite(), slMulFX(), clear_radar();
extern void draw_radar_dots(), find_radar_dots(), radar_task(), slDMAXCopy();

s32 check_target(number2)
    s16 number2;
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

s32 nearest_target(distance)
    s32 *distance;
{
    s32 x, z, best, least, i, far, away;

    x = player.position.x;
    z = player.position.z;
    best = -1;
    least = 0x40000000;
    for (i = 0; i < 16; i++) {
        if (check_target((s16)i)) {
            far = (s16)(targets[i].x - x >> 16);
            away = (s16)(targets[i].z - z >> 16);
            far = far * far + away * away;
            if (least > far) {
                least = far;
                best = i;
            }
        }
    }
    *distance = slSquart(least);
    return best;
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

void map_task(void)
{
    s8 unused[3];

    *((s32 *)bezier_points) = 0;
    slDMAXCopy(bezier_points, bezier_points, 2304, 17);
    if (!paused && !data_060596D8 && !camera && ~pad_new & 112)
        data_0605A63A = 1;
    if (stage != 4 && stage != 6 && ~pad_now[0] & 112)
        data_060596D8 = 64;
    if (data_060596D8) {
        data_060596D8--;
        big_map_shown = 0;
    } else
        big_map_shown = 1;
    if (big_map_shown) {
        radar_dot_counts[0] = (radar_dot_counts[1] = (radar_dot_counts[2] = (radar_dot_counts[3] = 0)));
        radar_dot_counts[4] = (radar_dot_counts[5] = 0);
        radar_dots[0] = data_060B8A00;
        radar_dots[1] = radar_dots[0] + 256;
        radar_dots[2] = radar_dots[1] + 256;
        radar_dots[3] = radar_dots[2] + 256;
        radar_dots[4] = radar_dots[3] + 256;
        find_radar_dots();
        radar_dots[0] = data_060B8A00;
        radar_dots[1] = radar_dots[0] + 256;
        radar_dots[2] = radar_dots[1] + 256;
        radar_dots[3] = radar_dots[2] + 256;
        radar_dots[4] = radar_dots[3] + 256;
        draw_radar_dots();
    }
    if (camera < 2)
        clear_radar(big_map_shown);
    if (!paused)
        radar_task();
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
    if ((u32)(*((s16 *)(&camera)) & 3) <= 1) {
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
