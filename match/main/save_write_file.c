/* by itself: its declarations differ from the others' */
#include "menu.h"
typedef struct { u8 year, month, day, hour, minute, week; } BackupDate;
extern s32 BIOS_BUP_VECTOR_ADDRESS;
#define BUP_SelPart ((s32 (*)())*(s32 *)(BIOS_BUP_VECTOR_ADDRESS + 4))
#define BUP_Write ((s32 (*)())*(s32 *)(BIOS_BUP_VECTOR_ADDRESS + 16))
#define BUP_Read ((s32 (*)())*(s32 *)(BIOS_BUP_VECTOR_ADDRESS + 20))
#define BUP_Dir ((s32 (*)())*(s32 *)(BIOS_BUP_VECTOR_ADDRESS + 28))
#define BUP_Verify ((s32 (*)())*(s32 *)(BIOS_BUP_VECTOR_ADDRESS + 32))
#define BUP_SetDate ((s32 (*)())*(s32 *)(BIOS_BUP_VECTOR_ADDRESS + 40))
typedef struct { u16 year; u8 month, day, hour, minute, second; } SmpcTime;
typedef struct { u8 unknown_0[4]; SmpcTime time; } SmpcStatus;
extern SmpcStatus *Smpc_Status;
extern s32 slDec2Hex();
extern void slRequestCommand();

s32 save_write_file(s32 device, BackupFile *file, u8 *data, u8 how)
{
    SmpcTime *time;
    BackupDate date;
    s32 result;

    if (!file->date) {
        time = &Smpc_Status->time;
        date.year = slDec2Hex(time->year) + 68;
        date.month = time->month & 15;
        date.week = time->month >> 4;
        date.day = slDec2Hex(time->day);
        date.hour = slDec2Hex(time->hour);
        date.minute = slDec2Hex(time->minute);
        file->date = BUP_SetDate(&date);
    }
    slRequestCommand(12, 0);
    result = BUP_Write(device, file, data, how);
    slRequestCommand(11, 0);
    return result;
}



