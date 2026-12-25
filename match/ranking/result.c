/* Result */
#include "menu.h"

extern u8 VDP2_VRAM[];
extern s32 data_060FFD30, data_060FFD34;
extern s16 ranking_result, ranking_time_left, menu_frames;
extern s32 clear_screens(), color_fade_task(), send_palettes(), slScrAutoDisp(), start_color_fade(), menu_frame(), show_prize();
extern s32 soft_reset_asked(), start_color_offset_fade();
extern void draw_result_frame(), free(), slBack1ColSet(), slCharNbg0(), slMapNbg0(), slPageNbg0(), slPlaneNbg0(), slScrTransparent();
extern void slSetScrTVMode(), slSynch(), slTVOff(), slVRAMMode(), end_result(), result_step(), slTVOn();

void init_result(void)
{
    s16 *p;
    s32 i;

    slTVOff();
    slSynch();
    clear_screens();
    slSetScrTVMode(0);
    slVRAMMode(3);
    slCharNbg0(0, 0);
    slPageNbg0(VDP2_VRAM, 1024, 0xC000);
    p = 0x25E20000;
    slMapNbg0(0x25E20000, 0x25E20000, 0x25E20000, 0x25E20000);
    slPlaneNbg0(0);
    slScrTransparent(0);
    slBack1ColSet(0x25E7FFFE, 0x8000);
    start_color_fade(1, 0, 0x1000, 2048, 0, 0);
    color_fade_task();
    send_palettes();
    for (i = 0; i <= 0x1FFF; i++) {
        *p = 3327;
        p++;
    }
    data_060FFD30 = (data_060FFD34 = 0);
    ranking_result = 0;
    ranking_time_left = 3600;
    *((s16 *)free) = 0;
    *((s16 *)((u8 *)free + 2)) = 128;
    *((s16 *)((u8 *)free + 6)) = 0;
    draw_result_frame();
    slScrAutoDisp(1);
}

void draw_result_letter(s32 letter, s16 *where, s32 color)
{
    u16 value;

    value = (letter % 5 * 3 + 3328 + letter / 5 * 48) | color;
    *where = value;
    where[1] = value + 1;
    where[2] = value + 2;
    where[64] = value + 16;
    where[65] = value + 17;
    where[66] = value + 18;
    where[128] = value + 32;
    where[129] = value + 33;
    where[130] = value + 34;
}

void show_result(void)
{
    Vector value = {-256, -256, -256};
    Vector value2 = {0, 0, 0};
    Vector value3 = {-80, -80, -80};

    init_result();
    start_color_offset_fade(0, 1, 16, &value, &value2);
    slSynch();
    slTVOn();
    slSynch();
    while (!ranking_result) {
        if (menu_frames > 16)
            result_step();
        menu_frame();
        if (soft_reset_asked())
            ranking_result = -1;
    }
    start_color_offset_fade(0, 1, 16, &value2, &value);
    end_result();
    if (ranking_result > 0)
        show_prize();
}

void put_kanji(u16 number, s16 *where)
{
    u16 value;

    value = number * 4;
    *where = value;
    where[1] = value + 1;
    where[64] = value + 2;
    where[65] = value + 3;
}
