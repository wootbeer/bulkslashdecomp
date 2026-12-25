#include "game.h"

extern u8 SND_StopSnd(void), SND_StopDsp(void), sound_change_map(u8 map);
extern s16 sound_map;
extern void slSynch(void);

u8 sound_try_all_off(u8 map)
{
    return SND_StopSnd();
}

u8 sound_try_dsp_stop(u8 map)
{
    return SND_StopDsp();
}

u8 sound_try_change_map(u8 map)
{
    sound_map = map;
    return sound_change_map(map);
}

void sound_set_map(u8 map)
{
    while (sound_try_all_off(map) == 1)
        slSynch();
    do
        slSynch();
    while (sound_try_dsp_stop(map) == 1);
    do
        slSynch();
    while (sound_try_change_map(map) == 1);
}

typedef struct {
    u8 *program;
    u16 program_size;
    u8 *area;
    u16 area_size;
} SndInit;

extern void SND_Init(SndInit *init);
extern int SND_SetTlVl(int volume);
extern void slDMACopy(void *from, void *to, int size), slDMAWait(void);
extern void sound_mark_maps_loaded(void), sound_reset_requests(void);

/* boot: what was in BOOTSND: the driver's program, its map, and the sounds of all stages */
void sound_start(u8 *boot)
{
    SndInit init;

    init.program = boot;
    init.program_size = 0x67F2;
    init.area = boot + 0xB800;
    init.area_size = 0x200;
    SND_Init(&init);
    SND_SetTlVl(15);
    sound_set_map(0);
    slDMACopy(boot + 0xB000, (void *)0x25A0B000, 0x800);
    slDMACopy(boot + 0xC000, (void *)0x25A14040, 0x30000);
    slDMAWait();
    sound_mark_maps_loaded();
    sound_reset_requests();
}
