/* Cd music */
#include "game.h"

typedef struct { s32 f0; u8 pad0[168]; s32 f172; } Of_data_060B8000;
extern Of_data_060B8000 file_buffer;
extern s32 cd_music_file;
extern u8 cd_music_files[];
extern u16 stereo;
extern s16 cd_music_fade, cd_music_fade_frames;
extern s32 GFS_NwFread(), SND_SetCdDaLev(), SND_SetCdDaPan(), open_file(), GFS_NwExecOne(), slDivFX(), slMulFX(), close_file();
extern void cd_music_stop(), memcpy();

void cd_music_play(s32 which)
{
    u8 values[32];

    memcpy(values, cd_music_files, 32);
    cd_music_stop();
    if (stereo) {
        SND_SetCdDaPan(-15, 15);
        SND_SetCdDaLev(6, 6);
    } else {
        SND_SetCdDaPan(0, 0);
        SND_SetCdDaLev(5, 5);
    }
    cd_music_file = open_file((u8 *)values + which * 4 * 4);
    GFS_NwFread(cd_music_file, 0x10000, &file_buffer, 0x8000000);
}

void cd_music_task(void)
{
    s32 most, level;

    if (cd_music_fade_frames >= 0) {
        cd_music_fade++;
        if (cd_music_fade > cd_music_fade_frames)
            cd_music_fade = cd_music_fade_frames;
        most = (stereo) ? (0x60000) : (0x50000);
        level = slDivFX(cd_music_fade_frames << 16, cd_music_fade_frames - cd_music_fade << 16);
        level = (s16)(slMulFX(most, level) >> 16);
        SND_SetCdDaLev(level, level);
        if (cd_music_fade == cd_music_fade_frames)
            cd_music_fade_frames = -1;
    }
    if (cd_music_file)
        GFS_NwExecOne(cd_music_file);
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
