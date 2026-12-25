/* Error */
#include "game.h"

extern s16 VDP2_CRAM[], data_060FFCE2, data_060FFD50, data_060FFD52, data_060FFD54, data_060FFD56, data_060FFD90, data_060FFD92, data_060FFDAC;
extern s16 data_060FFDD0, error_text_length, next_program;
extern u8 VDP2_VRAM[], pads_connected;
extern s32 data_060FFD30, data_060FFD34, data_060FFD40, data_060FFD44, error_texts[], BIOS_EXIT_TO_CDPLAYER[], pads;
extern s8 data_060FFC12;
extern s32 draw_kanji_text(), slDynamicFrame(), slLocate(), slScrAutoDisp(), allow_soft_reset();
extern void put_kanji(), slBack1ColSet(), slCharNbg0(), slCharNbg1(), slColOffsetA(), slColOffsetOn(), slMapNbg0(), slMapNbg1(), slPageNbg0();
extern void slPageNbg1(), slPlaneNbg0(), slPlaneNbg1(), slPriority(), slScrTransparent(), slSetScrTVMode(), slSynch(), slTVOff(), slTVOn();
extern void slVRAMMode();

void init_error_screen(void)
{
    s8 *colors;
    u16 *map;
    s16 i, character, x, y;

    slTVOff();
    slSynch();
    slSetScrTVMode(0);
    slDynamicFrame(1);
    slVRAMMode(3);
    slCharNbg0(0, 0);
    slPageNbg0(VDP2_VRAM, 0, 0xC000);
    slMapNbg0(0x25E0E000, 0x25E0E000, 0x25E0E000, 0x25E0E000);
    slPlaneNbg0(0);
    slCharNbg1(16, 0);
    slPageNbg1(0x25E20000, 256, 0xC000);
    slMapNbg1(0x25E3E000, 0x25E3E000, 0x25E3E000, 0x25E3E000);
    slPlaneNbg1(0);
    data_060FFCE2 = 0;
    data_060FFD90 = (data_060FFD92 = 0);
    data_060FFDAC = 0;
    data_060FFDD0 = 0;
    data_060FFD30 = (data_060FFD34 = (data_060FFD40 = (data_060FFD44 = 0)));
    data_060FFD50 = (data_060FFD52 = (data_060FFD54 = (data_060FFD56 = 0)));
    slColOffsetOn(2);
    slColOffsetA(-64, -64, -64);
    slScrTransparent(0);
    slPriority(1, 5);
    slPriority(0, 4);
    colors = (s8 *)0x25E0DFE0;
    for (i = 0; i <= 31; i++)
        *(colors++) = 0;
    map = (u16 *)0x25E0E000;
    for (i = 0; i <= 4095; i++)
        *(map++) = 1791;
    map = VDP2_CRAM;
    *(map++) = 0;
    *(map++) = 0xFFFF;
    character = 0;
    error_text_length = draw_kanji_text(error_texts[next_program], VDP2_VRAM);
    x = 0;
    y = 0;
    for (i = 0; i < error_text_length; i++) {
        put_kanji((u16)(character++), slLocate((u16)(x + 4), (u16)(y + 4)));
        x += 2;
        if (x > 31) {
            x = 0;
            y += 2;
        }
    }
    slBack1ColSet(0x25E7FFFE, 0x8000);
    slScrAutoDisp(0x1C0003);
    slSynch();
    slTVOn();
}

void error_loop(void)
{
    s32 last, answer;
    u16 pad, pressed;

    last = 0;
    data_060FFC12 = 1;
    allow_soft_reset(1);
    init_error_screen();
    switch (next_program) {
    case 0:
    case 1:
        for (;;)
            slSynch();
        break;
    case 2:
        answer = 0;
        do {
            slSynch();
            if (pads_connected && *((u8 *)pads) == 2)
                pad = *((u16 *)(pads + 2));
            else
                pad = 0xFFFF;
            pressed = ~last | pad;
            if (~pressed & 1024)
                answer = 1;
            if (~pressed & 256)
                answer = -1;
            last = pad;
        } while (!answer);
        if (answer < 0)
            (*((void (**)())BIOS_EXIT_TO_CDPLAYER))();
        break;
    case 3:
        answer = 0;
        do {
            slSynch();
            pad = *((u16 *)(pads + 2));
            pressed = ~last | pad;
            if (~pressed & 256)
                answer = 1;
            last = pad;
        } while (!answer);
        break;
    }
    allow_soft_reset(0);
}
