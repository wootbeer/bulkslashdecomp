/* by itself: its declarations differ from the others' */
#include "menu.h"
typedef struct { s8 f0[8]; } Of_save_levels;
typedef struct { u8 name[12], comment[11], language; u32 date, size; u16 blocks; } BackupFile;
typedef struct { u8 year, month, day, hour, minute, week; } BackupDate;
typedef struct { s16 status, device; u16 partition; s16 used; } SaveFile;
extern volatile u32 BIOS_BUP_VECTOR_ADDRESS;
extern SaveFile save_files[];
extern u8 save_names[][12];
extern s16 current_save;
#define BUP_SelPart ((s32 (*)())*(s32 *)(BIOS_BUP_VECTOR_ADDRESS + 4))
#define BUP_Write ((s32 (*)())*(s32 *)(BIOS_BUP_VECTOR_ADDRESS + 16))
#define BUP_Read ((s32 (*)())*(s32 *)(BIOS_BUP_VECTOR_ADDRESS + 20))
#define BUP_Dir ((s32 (*)())*(s32 *)(BIOS_BUP_VECTOR_ADDRESS + 28))
#define BUP_Verify ((s32 (*)())*(s32 *)(BIOS_BUP_VECTOR_ADDRESS + 32))
#define BUP_SetDate ((s32 (*)())*(s32 *)(BIOS_BUP_VECTOR_ADDRESS + 40))
typedef struct { s32 score; s8 stage, navigator, name[4]; s16 unknown_A; } Ranking;
typedef struct {
    s8 rankings[120];
    u8 navigators_cleared[8];
    s16 navigator_levels[8];
    s8 words[24];
    u8 navigators_cleared_count, difficulty, stereo, pad_type;
    s32 type;
} Save;
extern s8 save_levels[][8];
extern s32 save_scores[];
extern Save data_060B8000;

void read_all_saves(void)
{
    s32 i, j;
    u32 level;
    Save *save = &data_060B8000;
    BackupFile files[4];

    for (i = 0; i <= 3; i++) {
        save_scores[i] = 0;
        for (j = 0; j <= 6; j++)
            save_levels[i][j] = -1;
        if (!save_files[i].status) {
            BUP_SelPart(save_files[i].device, save_files[i].partition);
            if (BUP_Dir(save_files[i].device, save_names[i], 4, files) > 0 && files[0].size == 176 && !BUP_Read(save_files[i].device, save_names[i], save)) {
                save_scores[i] = *(s32 *)save->rankings;
                for (j = 0; j <= 6; j++) {
                    if (save->navigators_cleared[j]) {
                        level = (u16)save->navigator_levels[j] >> 13;
                        if (level > 1)
                            level = 2;
                        save_levels[i][j] = level;
                    } else
                        save_levels[i][j] = -1;
                }
            }
        }
    }
}
