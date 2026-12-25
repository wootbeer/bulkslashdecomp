/* Talk more */
#include "stage.h"

typedef struct { s32 f0; s32 f4; s32 f8; s32 f12; s32 f16; u8 pad0[4]; s16 f24; s16 f26; } Of_data_0605A690;
typedef struct { s16 f0; s16 f2; s16 f4; u8 pad0[2]; s16 f8; s16 f10; s16 f12; u8 pad1[2]; s32 f16; s16 f20; s16 f22; s16 f24; s16 f26; s16 f28; s16 f30; s16 f32; s16 f34; s16 f36; s16 f38; s16 f40; s16 f42; s16 f44; s16 f46; s16 f48; s16 f50; s16 f52; s16 f54; s16 f56; s16 f58; u8 pad2[2]; s16 f62; s16 f64; } Of_navigator_on;
extern Of_data_0605A690 data_0605A690;
extern Of_navigator_on navigator_on;
extern s32 data_060597AC[], time_left;
extern s16 data_0605A680, data_0605A6EE, navigator, second_battle, stage, navigator_level;
extern u8 data_060B4A00[];
extern void open_voice(), say_line(), slDMACopy(), load_faces(), stop_navigator();
extern s32 start_color_fade();

void start_navigator(void)
{
    s8 *p = (s8 *) (&navigator_on);
    s32 n = 68;
    s32 i;

    for (i = 0; i < n; i++)
        *(p++) = 0;
    data_0605A680 = 0;
    if (navigator >= 0) {
        navigator_on.f0 = 0x8000;
        while (time_left < data_060597AC[navigator_on.f62])
            navigator_on.f62++;
        navigator_on.f10 = data_0605A690.f26;
        navigator_on.f12 = data_0605A690.f24;
        open_voice(navigator);
        slDMACopy(0x20270000, data_060B4A00, 512);
        start_color_fade(1, 1280, 0x1500, 256, 0, 0);
        if (stage != 6 || !second_battle)
            say_line(1, 0);
    }
}

void next_navigator(void)
{
    stop_navigator();
    (*((u16 *)(&navigator)))++;
    if (*((u16 *)(&navigator)) > 6)
        *((u16 *)(&navigator)) = 0;
    navigator_level = 0;
    load_faces((s16)(*((u16 *)(&navigator))));
    start_navigator();
}
