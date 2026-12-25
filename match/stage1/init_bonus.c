/* by itself: its declarations differ from the others' */
#include "stage.h"
#include "stage.h"

typedef struct { s16 f0; s16 f2; s16 f4; s16 f6; s32 f8; s32 f12; s32 f16; s32 f20; } Of_data_0605A4B0;
extern s16 bonus_step[];
extern s16 data_0605A4C8;
extern s16 player_energy;
extern s32 time_left;
typedef struct { s16 flags, unknown_2, unknown_4, energy; s32 time_left, time_points, energy_points, total; } Bonus;
extern Bonus data_0605A4B0;
void init_bonus(s32 a0)
{
    s32 time, minutes, points;
    if (!a0) {
        bonus_step[0] = data_0605A4C8 = 0;
        data_0605A4B0.flags = 0;
        data_0605A4B0.unknown_2 = data_0605A4B0.unknown_4 = 0;
        data_0605A4B0.energy = 0;
        data_0605A4B0.total = a0;
        data_0605A4B0.energy_points = a0;
        data_0605A4B0.time_points = a0;
        data_0605A4B0.time_left = a0;
    } else {
        bonus_step[0] = 1;
        if (a0 > 1)
            data_0605A4C8 = 1;
        data_0605A4B0.flags = -0x8000;
        data_0605A4B0.unknown_2 = 0;
        data_0605A4B0.unknown_4 = 0;
        data_0605A4B0.energy = player_energy;
        time = data_0605A4B0.energy * 10000 / 0xA000;
        data_0605A4B0.energy_points = time * 10;
        if (data_0605A4B0.energy > 4095)
            data_0605A4B0.energy_points += 10000;
        data_0605A4B0.time_left = time_left;
        time = (u32)time_left / 30;
        if (time < 0) time = 0;
        data_0605A4B0.time_points = (minutes = time / 60, time -= minutes * 60, minutes * 100 + time) * 10;
        data_0605A4B0.total = data_0605A4B0.energy_points + data_0605A4B0.time_points;
    }
}

