/* by itself: its declarations differ from the others' */
#include "menu.h"
extern Of_data_060B8000 data_060B8000;
typedef struct { s32 f0; u8 pad0[168]; s32 f172; } Of_data_060B8000;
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
    s8 rankings[120], navigators_cleared[8];
    s16 navigator_levels[8];
    s8 words[24];
    u8 navigators_cleared_count, difficulty, stereo, pad_type;
    s32 type;
} Save;
extern void save_unpack();

s16 load_game(void)
{
    BackupFile files[4];
    s32 result;
    Save *save;

    if (save_files[current_save].status)
        return 0;
    result = -1;
    BUP_SelPart(save_files[current_save].device, save_files[current_save].partition);
    if (BUP_Dir(save_files[current_save].device, save_names[current_save], 4, files) > 0) {
        if (files[0].size == 176) {
            if (!BUP_Read(save_files[current_save].device, save_names[current_save], &(*(Save *)0x060B8000))) {
                if ((*(Save *)0x060B8000).type == 0x55534500 || (*(Save *)0x060B8000).type == 0x4E4F5553) {
                    result = 0;
                    save_unpack(&(*(Save *)0x060B8000));
                }
            }
        }
        if (result)
            save_files[current_save].status = -2;
    } else {
        save_files[current_save].status = 1;
        result = 0;
    }
    return result;
}
