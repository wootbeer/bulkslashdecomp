/* by itself: its declarations differ from the others' */
#include "menu.h"
typedef struct { u16 unit, partitions; } BackupConfig;
extern volatile u32 BIOS_BUP_VECTOR_ADDRESS;
extern SaveFile save_files[];
extern BackupConfig backup_config[];
extern u8 save_names[][12];
#define BUP_SelPart ((s32 (*)())*(s32 *)(BIOS_BUP_VECTOR_ADDRESS + 4))
#define BUP_Stat ((s32 (*)())*(s32 *)(BIOS_BUP_VECTOR_ADDRESS + 12))
#define BUP_Read ((s32 (*)())*(s32 *)(BIOS_BUP_VECTOR_ADDRESS + 20))
#define BUP_Delete ((s32 (*)())*(s32 *)(BIOS_BUP_VECTOR_ADDRESS + 24))
#define BUP_Dir ((s32 (*)())*(s32 *)(BIOS_BUP_VECTOR_ADDRESS + 28))
typedef struct { s8 rankings[120], navigators_cleared[8]; s16 navigator_levels[8]; s8 words[24]; u8 navigators_cleared_count, difficulty, stereo, pad_type; s32 type; } Save;
extern Save file_buffer;
extern void reset_save();
extern s32 slRequestCommand();
s32 find_saves(void)
{
    s32 status[6];
    BackupFile files[4];
    s32 size, used, unused, device, partition;
    s32 count;
    Save *data;
    s16 save, found, bad, good;

    reset_save();
    bad = 0;
    size = 176;
    for (device = 0; device < 2; device++) {
        if (BUP_Stat(device, size, status) == 2) {
            bad++;
            break;
        }
    }
    if (bad) {
        if (!device)
            return -3;
        return -4;
    }
    unused = used = -1;
    for (save = 0, size = 176; save < 4; save++) {
        found = 0;
        data = &file_buffer;
        save_files[save].status = -1;
        for (device = 0; device < 2; device++) {
            for (partition = 0; partition < backup_config[device].partitions; partition++) {
                if (!BUP_SelPart(device, (u16)partition)) {
                    if (BUP_Dir(device, save_names[save], 4, files) > 0) {
                        good = 0;
                        if (files[0].size == size) {
                            if (!BUP_Read(device, save_names[save], data)) {
                                if (data->type == 0x55534500) {
                                    good = 1;
                                    if (used < 0)
                                        used = save;
                                }
                                if (data->type == 0x4E4F5553) {
                                    good = 1;
                                    if (unused < 0)
                                        unused = save;
                                }
                            }
                        }
                        if (good) {
                            save_files[save].device = device;
                            save_files[save].partition = partition;
                            save_files[save].status = 0;
                            found++;
                            break;
                        } else {
                            slRequestCommand(12, 0);
                            if (BUP_Delete(device, save_names[save])) {
                                save_files[save].device = device;
                                save_files[save].partition = partition;
                                save_files[save].status = -2;
                            }
                            slRequestCommand(11, 0);
                        }
                    }
                }
            }
            if (found)
                break;
        }
    }
    if (used < 0) {
        if (unused < 0)
            unused = 0;
        used = unused;
    }
    for (save = 0; save < 4; save++) {
        found = 0;
        if (save_files[save].status == -1) {
            for (device = 0; device < 2; device++) {
                for (partition = 0; partition < backup_config[device].partitions; partition++) {
                    if (!BUP_SelPart(device, (u16)partition)) {
                        count = BUP_Stat(device, size, status);
                        if (!count && status[5]) {
                            save_files[save].device = device;
                            save_files[save].partition = partition;
                            save_files[save].status = 1;
                            found++;
                            break;
                        }
                    }
                }
                if (found)
                    break;
            }
        }
    }
    bad = 0;
    count = 4;
    for (save = 0; save < 4; save++) {
        if (save_files[save].status < 0)
            count--;
        if (save_files[save].status == -2)
            bad--;
    }
    if (count > 0)
        return used;
    if (bad < 0)
        return -2;
    return -1;
}



