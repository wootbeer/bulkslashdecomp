/* Saves */
#include "game.h"

typedef struct { u8 pad0[2]; u16 f2; } Of_backup_config;
typedef struct { s8 rankings[120], navigators_cleared[8]; s16 navigator_levels[8]; s8 words[24]; u8 navigators_cleared_count, difficulty, stereo, pad_type; s32 type; } Save;
extern Of_backup_config backup_config[];
extern s32 BIOS_BUP_LIB_ADDRESS[];
extern u8 backup_work[], backup_library[];
extern SaveFile save_files[];
extern s16 saved_words[], difficulty, navigator_levels[], navigators_cleared_count;
extern s8 navigators_cleared[];
extern u16 pad_type, stereo;
extern Ranking rankings[];
extern s32 slRequestCommand(), reset_rankings(), slGetSoundOutput();

void backup_init(void)
{
    slRequestCommand(12, 0);
    (*((void (**)())BIOS_BUP_LIB_ADDRESS))(backup_library, backup_work, backup_config);
    slRequestCommand(11, 0);
    slRequestCommand(13, 0);
}

void set_current_save(s16 number)
{
    s16 *p;
    s32 i, save_files_now;

    i = 0;
    save_files_now = (u16 *)save_files;
    for (; i <= 3; i++) {
        p = i * 8 + save_files_now + 6;
        *p = 0;
        if (i == number)
            *p = 1;
    }
}

void reset_save(void)
{
    s32 i;

    reset_rankings();
    for (i = 0; i <= 6; i++) {
        ((u8 *)navigators_cleared)[i] = 0;
        navigator_levels[i] = 0;
    }
    for (i = 0; i <= 21; i++)
        saved_words[i] = 0;
    navigators_cleared_count = 0;
    pad_type = 0;
    difficulty = 1;
    stereo = 0;
    if ((u8)slGetSoundOutput() == 1)
        stereo = 1;
}

s32 save_pack(save)
    Save *save;
{
    s8 *to;
    s8 *from;
    s32 i;

    to = (s8 *)save;
    from = (s8 *)rankings;
    for (i = 0; (u32)i <= 119; i++)
        *(to++) = *(from++);
    for (i = 0; i <= 7; i++)
        save->navigators_cleared[i] = navigators_cleared[i];
    for (i = 0; i <= 7; i++)
        save->navigator_levels[i] = navigator_levels[i];
    for (i = 0; i <= 21; i++)
        save->words[i] = saved_words[i];
    save->navigators_cleared_count = navigators_cleared_count;
    save->difficulty = difficulty;
    save->stereo = stereo;
    save->pad_type = pad_type;
    return sizeof(Save);
}

void save_unpack(save)
    Save *save;
{
    s8 *from;
    s8 *to;
    s32 i;

    from = (s8 *)save;
    to = (s8 *)rankings;
    for (i = 0; (u32)i <= 119; i++)
        *(to++) = *(from++);
    for (i = 0; i <= 7; i++)
        navigators_cleared[i] = save->navigators_cleared[i];
    for (i = 0; i <= 7; i++)
        navigator_levels[i] = save->navigator_levels[i];
    for (i = 0; i <= 21; i++)
        saved_words[i] = save->words[i];
    navigators_cleared_count = save->navigators_cleared_count;
    difficulty = save->difficulty;
    stereo = save->stereo;
    pad_type = save->pad_type;
}
