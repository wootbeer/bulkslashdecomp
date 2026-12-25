/* Cd music */
#include "game.h"

typedef struct { s32 f0; u8 pad0[168]; s32 f172; } Of_data_060B8000;
extern Of_data_060B8000 data_060B8000;
extern s32 cd_music_file;
extern u8 data_06007898[];
extern u16 stereo;
extern s16 cd_music_fade, cd_music_fade_frames;
extern s32 GFS_NwFread(), SND_SetCdDaLev(), SND_SetCdDaPan(), open_file(), close_file();
extern void cd_music_stop(), memcpy();

void cd_music_play(s32 which)
{
    u8 values[32];

    memcpy(values, data_06007898, 32);
    cd_music_stop();
    if (stereo) {
        SND_SetCdDaPan(-15, 15);
        SND_SetCdDaLev(6, 6);
    } else {
        SND_SetCdDaPan(0, 0);
        SND_SetCdDaLev(5, 5);
    }
    cd_music_file = open_file((u8 *)values + which * 4 * 4);
    GFS_NwFread(cd_music_file, 0x10000, &data_060B8000, 0x8000000);
}

void cd_music_fade_out(s16 frames)
{
    cd_music_fade_frames = frames;
    cd_music_fade = 0;
}

void cd_music_stop(void)
{
    cd_music_fade_frames = -1;
    cd_music_fade = 0;
    if (cd_music_file)
        close_file(cd_music_file);
    cd_music_file = 0;
}
