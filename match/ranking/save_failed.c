/* Save failed */
#include "menu.h"

extern s16 ranking_result;
extern s32 VDP2_SCYIN1, VDP2_SCXIN1, VDP2_SCYIN0, VDP2_SCXIN0;
extern u8 VDP2_VRAM[];
extern u16 menu_pad_new;
extern s32 start_color_fade(), slScrAutoDisp(), slLocate(), slDynamicFrame(), send_palettes(), draw_kanji_text(), color_fade_task();
extern s32 clear_screens(), read_menu_pad(), menu_frame(), soft_reset_asked();
extern void slVRAMMode(), slTVOn(), slTVOff(), slSynch(), slSetScrTVMode(), slScrTransparent(), slPriority(), slPlaneNbg1(), slPlaneNbg0();
extern void slPageNbg1(), slPageNbg0(), slMapNbg1(), slMapNbg0(), slColOffsetOn(), slColOffsetA(), slCharNbg1(), slCharNbg0(), slBack1ColSet();
extern void put_kanji();

void init_save_failed(void)
{
    s16 *map;
    s8 *to;
    u8 *message = "\213L\230^\202\360\220\263\202\265\202\255\225\333\221\266\202\267\202\351\202\261\202\306\202\252\202\305\202\253\202\334\202\271\202\361\202\305\202\265\202\275\201B\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\202a\203{\203^\203\223\202\305\226\337\202\350\202\334\202\267";
    s16 i, character, length, x, y;

    slTVOff();
    slSynch();
    clear_screens();
    slSetScrTVMode(0);
    slDynamicFrame(1);
    slVRAMMode(3);
    slCharNbg0(0, 0);
    slPageNbg0(0x25E20000, 512, 0xC000);
    slMapNbg0(0x25E2E000, 0x25E2E000, 0x25E2E000, 0x25E2E000);
    slPlaneNbg0(0);
    slCharNbg1(16, 0);
    slPageNbg1(VDP2_VRAM, 512, 0xC000);
    slMapNbg1(0x25E12000, 0x25E12000, 0x25E12000, 0x25E12000);
    slPlaneNbg1(0);
    slColOffsetOn(2);
    slColOffsetA(-64, -64, -64);
    slScrTransparent(0);
    slPriority(1, 5);
    slPriority(0, 4);
    to = 635625440;
    for (i = 0; i <= 31; i++) {
        *to = 0;
        to++;
    }
    map = 0x25E2E000;
    for (i = 0; i <= 4095; i++) {
        *map = 1791;
        map++;
    }
    character = 0;
    length = draw_kanji_text(message, 0x25E20000);
    x = 0;
    y = 0;
    for (i = 0; i < length; i++) {
        put_kanji((u16)(character++), slLocate((u16)(x + 4), (u16)(y + 4)));
        x += 2;
        if (x > 31) {
            x = 0;
            y += 2;
        }
    }
    slBack1ColSet(0x25E7FFFE, 0x8000);
    start_color_fade(1, 0, 0x1000, 2048, 0, 0);
    color_fade_task();
    send_palettes();
    VDP2_SCXIN0 = (VDP2_SCYIN0 = (VDP2_SCXIN1 = (VDP2_SCYIN1 = 0)));
    ranking_result = 0;
    slScrAutoDisp(0x1C0003);
    slSynch();
    slTVOn();
}

void save_failed_step(void)
{
    read_menu_pad();
    if (~menu_pad_new & 256)
        ranking_result = 1;
}

void end_save_failed(void)
{
    s32 i;

    for (i = 0; i < 32; i++)
        menu_frame();
}

void save_failed(void)
{
    init_save_failed();
    while (!ranking_result) {
        save_failed_step();
        menu_frame();
        if (soft_reset_asked())
            ranking_result = -1;
    }
    end_save_failed();
}
