/* Stage more */
#include "stage.h"

typedef struct { u16 f0; } Of_strength;
typedef struct { s16 step, unknown_2, count, energy; s32 time_left, time_points, energy_points, total; } Bonus;
extern Player player;
extern Of_strength strength;
extern s16 bonus_step[], bonus_on, stage;
extern s32 score;
extern Bonus bonus;
extern void clear_bonus(), draw_big_number(), slDMACopy(), split_digits();
extern s32 draw_score(), put_picture(), sound_play(), text_locate();

s32 bonus_task(void)
{
    u8 digits[12];
    s32 n, to, shown, n_now;
    s16 most;

    n = bonus_step[0];
    n_now = n;
    if (n_now <= 15) {
        to = n_now;
        to--;
        shown = to << 10;
        shown += 0x25E5E000;
        to <<= 10;
        to += 0x25E78000;
        slDMACopy(shown, 0x060B8000, 1024);
        slDMACopy(0x060B8000, to, 1024);
        bonus_step[0]++;
        if (bonus_step[0] > 8) {
            bonus_step[0] = 16;
            bonus.count = 0;
            bonus.unknown_2 = 0;
        }
    } else
        switch (bonus_step[0] - 16) {
        case 0:
            if (!(bonus.unknown_2 & 3)) {
                switch (bonus.count) {
                case 0:
                    put_picture(text_locate(12, 4), 2, 10, 0x8C80);
                    break;
                case 1:
                    put_picture(text_locate(24, 4), 2, 2, (s16)(stage * 2) + 0x8CC0);
                    break;
                case 2:
                    put_picture(text_locate(20, 7), 2, 10, 0x8CA0);
                    break;
                case 3:
                    bonus_step[0]++;
                    bonus.count = -1;
                    break;
                }
                bonus.count++;
            }
            break;
        case 1:
            if (!bonus.count) {
                put_picture(text_locate(12, 10), 2, 4, 0x8C20);
                put_picture(text_locate(17, 10), 2, 5, 0x8C24);
            }
            bonus.count++;
            shown = bonus.energy_points * bonus.count;
            shown = (u32)shown >> 4;
            split_digits(shown, digits);
            draw_big_number(text_locate(22, 10), digits, 0x8C00);
            if (bonus.count > 15) {
                bonus_step[0]++;
                bonus.count = 0;
            }
            break;
        case 2:
            if (!bonus.count) {
                put_picture(text_locate(12, 14), 2, 4, 0x8C40);
                put_picture(text_locate(17, 14), 2, 5, 0x8C24);
            }
            bonus.count++;
            shown = bonus.time_points * bonus.count;
            split_digits(shown = (u32)shown >> 4, digits);
            draw_big_number(text_locate(22, 14), digits, 0x8C00);
            if (bonus.count > 15) {
                bonus_step[0]++;
                bonus.count = 0;
            }
            break;
        case 3:
            put_picture(text_locate(17, 18), 2, 5, 0x8C60);
            split_digits(bonus.total, digits);
            draw_big_number(text_locate(22, 18), digits, 0x8C00);
            score += bonus.total;
            if (0xF423F < (u32)score)
                score = 0xF423F;
            draw_score();
            if (bonus.energy < 0x1000) {
                shown = (u32)(bonus.total * 2048) / 20000;
                most = 1024;
                if (strength.f0 > 0x3FFF)
                    most >>= 1;
                player.energy_change += (most += shown);
            }
            bonus_step[0]++;
            bonus.unknown_2 = 0;
            break;
        case 4:
            if (bonus.unknown_2 == 16)
                if (bonus_on) {
                    put_picture(text_locate(13, 22), 2, 14, 0x8CE0);
                    sound_play(24);
                }
            if (bonus.unknown_2 > 96) {
                clear_bonus();
                bonus_step[0] = 0;
            }
            break;
        }
    bonus.unknown_2++;
    return bonus_step[0];
}
