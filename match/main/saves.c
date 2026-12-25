/* Saves */
#include "game.h"

typedef struct { u8 pad0[2]; u16 f2; } Of_backup_config;
typedef struct { s16 f0; } Of_saved_words;
extern Of_backup_config backup_config[];
extern s32 BIOS_BUP_LIB_ADDRESS[];
extern u8 data_060AA000[], data_060AC000[], navigators_cleared[];
extern SaveFile save_files[];
extern Of_saved_words saved_words[];
extern s16 difficulty, navigator_levels[], navigators_cleared_count;
extern u16 pad_type, stereo;
extern s32 slRequestCommand(), reset_rankings(), slGetSoundOutput();

void backup_init(void)
{
    slRequestCommand(12, 0);
    (*((void (**)())BIOS_BUP_LIB_ADDRESS))(data_060AC000, data_060AA000, backup_config);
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
        navigators_cleared[i] = 0;
        navigator_levels[i] = 0;
    }
    for (i = 0; i <= 21; i++)
        saved_words[i].f0 = 0;
    navigators_cleared_count = 0;
    pad_type = 0;
    difficulty = 1;
    stereo = 0;
    if ((u8)slGetSoundOutput() == 1)
        stereo = 1;
}
