#include "game.h"

extern u8 VDP2_VRAM[], VDP2_CRAM[], loading_map[], loading_tiles[], loading_colors[];
extern u16 file_buffer[], file_buffer_next[], loading_map_work[];
extern s16 VDP2_WCTLA, VDP2_WCTLB;
extern int slScrAutoDisp(int), slDynamicFrame(int);
extern void slSetScrTVMode(int), slBack1ColSet(void *, int), slColOffsetOn(int), slTVOff(void), slSynch(void);
extern void slCharNbg0(int, int), slPageNbg0(void *, void *, int), slPlaneNbg0(int);
extern void slMapNbg0(void *, void *, void *, void *), slScrPosNbg0(int, int);
extern void slDMAXCopy(void *from, void *to, int size, int mode), slDMAWait(void), slTVOn(void);
void show_loading_screen(int page)
{
    s16 pos[3] = { 0, 0, 0 };
    u8 *font, *map;
    s16 first, i;
    u16 *p;

    font = VDP2_VRAM;
    page &= 31;
    font += page * 0x4000;
    first = page & 1 ? 0x200 : 0;
    map = font + 0x2000;
    slScrAutoDisp(0);
    slSetScrTVMode(0);
    slDynamicFrame(1);
    slBack1ColSet(font + 0x1FF0, 0);
    slColOffsetOn(0);
    slTVOff();
    slSynch();
    slCharNbg0(0, 0);
    slPageNbg0(font, 0, 0x8000);
    slPlaneNbg0(0);
    slMapNbg0(map, map, map, map);
    slScrPosNbg0(0, 0);
    file_buffer[0] = first;
    slDMAXCopy(file_buffer, file_buffer_next, 0xC00, 7);
    slDMAXCopy(loading_map, loading_map_work, 0x400, 7);
    slDMAWait();
    p = loading_map_work;
    for (i = 0; i < 0x200; i++)
        *p++ += first;
    slDMAXCopy(loading_tiles, font, 0x1000, 7);
    slDMAXCopy(loading_colors, VDP2_CRAM, 32, 7);
    slDMAXCopy(file_buffer, map, 0x1000, 7);
    slDMAWait();
    VDP2_WCTLA = 0;
    VDP2_WCTLB = 0;
    slScrAutoDisp(1);
    slSynch();
    slTVOn();
    slSynch();
}
