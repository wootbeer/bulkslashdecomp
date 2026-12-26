/* Error */
#include "game.h"

extern s16 VDP2_CRAM[], VDP2_MZCTL, VDP2_SCXN2, VDP2_SCYN2, VDP2_SCXN3, VDP2_SCYN3, VDP2_WCTLA, VDP2_WCTLB, VDP2_CCCTL;
extern s16 VDP2_CLOFEN, error_text_length, next_program;
extern u8 VDP2_VRAM[], pads_connected;
extern s32 VDP2_SCXIN0, VDP2_SCYIN0, VDP2_SCXIN1, VDP2_SCYIN1, error_texts[], BIOS_EXIT_TO_CDPLAYER[], pads;
extern s8 SynchConst;
extern s32 draw_kanji_text(), slDynamicFrame(), slLocate(), slScrAutoDisp(), allow_soft_reset();
extern void put_kanji(), slBack1ColSet(), slCharNbg0(), slCharNbg1(), slColOffsetA(), slColOffsetOn(), slMapNbg0(), slMapNbg1(), slPageNbg0();
extern void slPageNbg1(), slPlaneNbg0(), slPlaneNbg1(), slPriority(), slScrTransparent(), slSetScrTVMode(), slSynch(), slTVOff(), slTVOn();
extern void slVRAMMode();
extern void error_loop();

void error_main(void)
{
    error_loop();
}

void error_main_2(void)
{
    error_loop();
}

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
    VDP2_MZCTL = 0;
    VDP2_WCTLA = (VDP2_WCTLB = 0);
    VDP2_CCCTL = 0;
    VDP2_CLOFEN = 0;
    VDP2_SCXIN0 = (VDP2_SCYIN0 = (VDP2_SCXIN1 = (VDP2_SCYIN1 = 0)));
    VDP2_SCXN2 = (VDP2_SCYN2 = (VDP2_SCXN3 = (VDP2_SCYN3 = 0)));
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
    SynchConst = 1;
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
