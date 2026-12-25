#include "game.h"

/* What the startup code of the C library would call */
extern void main(void);

void sub_06004040(void)
{
    main();
}

extern s16 soft_reset_exits, soft_reset_flag;
extern u8 pads_connected;                /* pads connected */
extern u8 *pads;               /* pads */
extern void (*BIOS_EXIT_TO_CDPLAYER)(void);
extern int CDC_GetHirqReq(void);

void check_soft_reset(void)
{
    if (CDC_GetHirqReq() & 0x20)
        BIOS_EXIT_TO_CDPLAYER();
    if (pads_connected) {
        if (pads[0] == 2 && !(*(u16 *)(pads + 2) & 0x0F00)) {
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

extern void slSynchFunction(void (*f)(void));

void install_soft_reset(void)
{
    slSynchFunction(0);
    slSynchFunction(check_soft_reset);
}

/* Has the PCM library called at each vertical blank */
extern void slIntFunction(void (*f)(void)), PCM_VblIn(void);

void install_vblank(void)
{
    slIntFunction(0);
    slIntFunction(PCM_VblIn);
}
