/* by itself: its declarations differ from the others' */
#include "stage.h"
#include "stage.h"

extern s16 bonus_step[];
extern s16 bonus_on;
extern s16 player_energy;
extern s32 time_left;
extern Bonus bonus;
void init_bonus(s32 kind)
{
    s32 time, minutes, points;
    if (!kind) {
        bonus_step[0] = bonus_on = 0;
        bonus.step = 0;
        bonus.unknown_2 = bonus.count = 0;
        bonus.energy = 0;
        bonus.total = kind;
        bonus.energy_points = kind;
        bonus.time_points = kind;
        bonus.time_left = kind;
    } else {
        bonus_step[0] = 1;
        if (kind > 1)
            bonus_on = 1;
        bonus.step = -0x8000;
        bonus.unknown_2 = 0;
        bonus.count = 0;
        bonus.energy = player_energy;
        time = bonus.energy * 10000 / 0xA000;
        bonus.energy_points = time * 10;
        if (bonus.energy > 4095)
            bonus.energy_points += 10000;
        bonus.time_left = time_left;
        time = (u32)time_left / 30;
        if (time < 0) time = 0;
        bonus.time_points = (minutes = time / 60, time -= minutes * 60, minutes * 100 + time) * 10;
        bonus.total = bonus.energy_points + bonus.time_points;
    }
}
