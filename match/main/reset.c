#include "game.h"

extern s16 soft_reset_exits, soft_reset_flag;
extern u8 data_0601C642;                /* pads connected */
extern u8 *data_0601C63C;               /* pads */
extern void (*BIOS_EXIT_TO_CDPLAYER)(void);
extern int sub_0600DEE0(void);

void check_soft_reset(void)
{
    if (sub_0600DEE0() & 0x20)
        BIOS_EXIT_TO_CDPLAYER();
    if (data_0601C642) {
        if (data_0601C63C[0] == 2 && !(*(u16 *)(data_0601C63C + 2) & 0x0F00)) {
            soft_reset_flag = 1;
            if (soft_reset_exits)
                BIOS_EXIT_TO_CDPLAYER();
        }
    }
}

void allow_soft_reset(int exits)
{
    soft_reset_exits = exits;
    soft_reset_flag = 0;
}

int soft_reset_asked(void)
{
    return soft_reset_flag;
}

extern void sub_0601CB48(void (*f)(void));

void install_soft_reset(void)
{
    sub_0601CB48(0);
    sub_0601CB48(check_soft_reset);
}
