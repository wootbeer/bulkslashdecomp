/* by itself: its declarations differ from the others' */
#include "menu.h"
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
typedef struct { s8 rankings[120], navigators_cleared[8]; s16 navigator_levels[8]; s8 words[24]; u8 navigators_cleared_count, difficulty, stereo, pad_type; s32 type; } Save;
extern Save file_buffer;
extern u8 save_comment[];
extern void strncpy();
extern s32 save_pack(), save_write_file();

s16 save_game(void)
{
    s32 status[6];
    BackupFile file;
    s32 size, result;

    if (save_files[current_save].status < 0)
        return 0;
    size = save_pack(&file_buffer);
    file_buffer.type = 0x4E4F5553;
    if (save_files[current_save].used)
        file_buffer.type = 0x55534500;
    strncpy(file.name, save_names[current_save], 11);
    strncpy(file.comment, save_comment, 10);
    file.language = 1;
    file.size = size;
    file.date = 0;
    BUP_SelPart(save_files[current_save].device, save_files[current_save].partition);
    result = save_write_file(save_files[current_save].device, &file, &file_buffer, 0);
    if (!result) {
        result = BUP_Verify(save_files[current_save].device, save_names[current_save], &file_buffer);
        if (!result)
            save_files[current_save].status = 0;
    }
    return result;
}



